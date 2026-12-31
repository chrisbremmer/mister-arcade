// Arcade ABI v1. Everything here runs on the 50 MHz video clock.
// The raster, display and audio can keep running when the CPU stops.
module vault_soc(
    input logic clk, reset, tick,
    input logic [7:0] pad,
    input logic [11:0] overflow_bcd,
    input logic downloading, ld_wr,
    input logic [26:0] ld_addr,
    input logic [7:0] ld_data,
    output logic wr,
    output logic [5:0] addr,
    output logic [39:0] data,
    output logic [5:0] sound,
    output logic [15:0] frame,
    output logic [31:0] debug0, debug1, cycles, fault,
    output logic loaded, armed, committed
);
    wire valid, fetch, trap;
    wire [31:0] address, wdata, rdata;
    wire [3:0] strb;
    logic ready;
    wire [31:0] instruction;
    wire [15:0] image_bytes;
    wire invalid;
    vault_loader loader(
        .clk(clk), .reset(reset), .downloading(downloading),
        .ld_wr(ld_wr), .ld_addr(ld_addr), .ld_data(ld_data),
        .read_addr(address[15:2]), .instruction(instruction),
        .image_bytes(image_bytes), .loaded(loaded), .invalid(invalid)
    );

    // Restart after reset or reload. Clear working RAM over 4096 clocks.
    logic [12:0] scrub;
    logic [2:0] error;
    wire restart = reset || downloading || !loaded;
    wire running = !restart && scrub[12] && error == 0;
    assign fault = {29'd0, invalid ? 3'd1 : error};
    always_ff @(posedge clk) begin
        if (restart) scrub <= 0;
        else if (!scrub[12]) scrub <= scrub + 1'b1;
    end

    picorv32 #(
        .ENABLE_COUNTERS(0), .ENABLE_COUNTERS64(0), .BARREL_SHIFTER(1),
        .ENABLE_MUL(1), .ENABLE_DIV(1), .COMPRESSED_ISA(0), .ENABLE_IRQ(0),
        .CATCH_ILLINSN(1), .CATCH_MISALIGN(1), .PROGADDR_RESET(0)
    ) cpu (
        .clk(clk), .resetn(running), .trap(trap),
        .mem_valid(valid), .mem_instr(fetch), .mem_ready(ready),
        .mem_addr(address), .mem_wdata(wdata), .mem_wstrb(strb), .mem_rdata(rdata),
        .mem_la_read(), .mem_la_write(), .mem_la_addr(), .mem_la_wdata(), .mem_la_wstrb(),
        .pcpi_valid(), .pcpi_insn(), .pcpi_rs1(), .pcpi_rs2(),
        .pcpi_wr(1'b0), .pcpi_rd(32'b0), .pcpi_wait(1'b0), .pcpi_ready(1'b0),
        .irq(32'b0), .eoi(), .trace_valid(), .trace_data()
    );

    // One synchronous read, then acknowledge while the request is stable.
    // Apply side effects only on the acknowledging edge, never on a trap.
    always_ff @(posedge clk) ready <= running && valid && !ready;
    wire transfer = valid && ready && running && !trap;
    wire program_hit = address < {16'd0, image_bytes};
    wire ram_hit = address[31:14] == 18'h4;
    wire reg_hit = address[31:8] == 24'h100000;
    wire slot_hit = address[31:9] == 23'h080008;
    wire [7:0] offset = address[7:0];
    wire store = |strb;
    wire reg_read = reg_hit && offset <= 8'h18;
    wire reg_write = reg_hit && offset >= 8'h1c && offset <= 8'h30;
    wire good_store = ram_hit || (&strb && (reg_write || slot_hit));
    wire good_load = program_hit || ram_hit || reg_read;
    wire bad_bus = transfer && !fetch && !(store ? good_store : good_load);
    wire mmio = transfer && !fetch && (&strb) && (reg_write || slot_hit);

    logic [31:0] ram [0:4095];
    logic [31:0] ram_q;
    wire [11:0] ram_addr = scrub[12] ? address[13:2] : scrub[11:0];
    wire [31:0] ram_in = scrub[12] ? wdata : 32'd0;
    wire [3:0] lanes = !scrub[12] ? 4'hf :
                        (transfer && !fetch && ram_hit ? strb : 4'd0);
    integer lane;
    always_ff @(posedge clk) begin
        for (lane = 0; lane < 4; lane = lane + 1)
            if (lanes[lane])
                ram[ram_addr][lane*8 +: 8] <= ram_in[lane*8 +: 8];
        ram_q <= ram[ram_addr];
    end

    logic [31:0] frame_id, io_q;
    logic [7:0] buttons;
    logic [11:0] overflows;
    logic [19:0] elapsed;
    logic active, pending;
    wire deadline = active && elapsed == 20'd59999;
    wire writable = active && !pending && !deadline;
    always_ff @(posedge clk) begin
        case (offset)
            8'h00: io_q <= 1;
            8'h04: io_q <= frame_id;
            8'h08: io_q <= {24'd0, armed ? buttons : pad};
            8'h0c: io_q <= {20'd0, overflows};
            8'h10: io_q <= {12'd0, elapsed};
            8'h14: io_q <= {28'd0, pending, writable, armed, loaded};
            8'h18: io_q <= fault;
            default: io_q <= 0;
        endcase
    end
    // A speculative fetch one word beyond the program can be discarded by
    // a taken branch. Return an illegal opcode so only execution traps.
    assign rdata = program_hit ? instruction :
                   fetch ? 32'd0 : ram_hit ? ram_q : io_q;

    // Require 128 words in order, plus one of each scalar in any order.
    // Once submitted, staging memory cannot be modified before publication.
    logic [7:0] words;
    logic [3:0] seen;
    logic [15:0] next_frame;
    logic [5:0] next_sound;
    logic [31:0] next_debug0, next_debug1;
    wire [1:0] field = offset[3:2];
    wire valid_slot = words == {1'b0,address[8:2]} && (!address[2] || wdata[31:3] == 0);
    wire valid_commit = words == 128 && (&seen) && wdata == frame_id;
    logic protocol;
    always_comb begin
        protocol = 0;
        if (mmio) begin
            if (slot_hit) protocol = !writable || !valid_slot;
            else case (offset)
                8'h1c: protocol = armed || wdata != 1;
                8'h30: protocol = !writable || !valid_commit;
                default: protocol = !writable || seen[field] ||
                    (offset == 8'h20 && |wdata[31:16]) ||
                    (offset == 8'h24 && |wdata[31:6]);
            endcase
        end
    end

    // Sticky fail-stop diagnostics. A missed submission never replaces the
    // displayed picture or repeats the previous sound mask.
    logic [2:0] fatal;
    always_comb begin
        fatal = 0;
        if (trap) fatal = 2;
        else if (bad_bus) fatal = 3;
        else if (deadline && !pending) fatal = 5;
        else if (protocol) fatal = 4;
        else if (!armed && &elapsed) fatal = 6;
    end
    wire publish = running && deadline && pending && fatal == 0;
    always_ff @(posedge clk) begin
        if (restart) begin
            error <= 0;
            armed <= 0;
            active <= 0;
            pending <= 0;
            frame_id <= 0;
            overflows <= 0;
            buttons <= 0;
            elapsed <= 0;
            cycles <= 0;
            seen <= 0;
            words <= 0;
        end else if (running) begin
            if (fatal != 0) error <= fatal;
            else begin
                if (!(&elapsed)) elapsed <= elapsed + 1'b1;
                if (tick && armed) begin
                    active <= 1;
                    elapsed <= 0;
                    buttons <= pad;
                    overflows <= overflow_bcd;
                    frame_id <= frame_id + 1'b1;
                    seen <= 0;
                    words <= 0;
                end
                if (publish) begin
                    active <= 0;
                    pending <= 0;
                end
                if (mmio) begin
                    if (slot_hit) words <= words + 1'b1;
                    else case (offset)
                        8'h1c: armed <= 1;
                        8'h30: begin
                            pending <= 1;
                            cycles <= {12'd0,elapsed} + 1'b1;
                        end
                        default: begin
                            seen[field] <= 1;
                            case (field)
                                0: next_frame <= wdata[15:0];
                                1: next_sound <= wdata[5:0];
                                2: next_debug0 <= wdata;
                                3: next_debug1 <= wdata;
                            endcase
                        end
                    endcase
                end
            end
        end
    end

    // Row 0 construction starts at tick + 66864. A fixed-time launch at
    // +60000 leaves room to drain all 64 slots even if the CPU then faults.
    logic [31:0] low [0:63];
    logic [2:0] high [0:63];
    logic [31:0] low_q;
    logic [2:0] high_q;
    wire [5:0] read_slot = publish ? 6'd0 : addr + 1'b1;
    always_ff @(posedge clk) begin
        if (mmio && slot_hit && !protocol) begin
            if (address[2]) high[address[8:3]] <= wdata[2:0];
            else low[address[8:3]] <= wdata;
        end
        low_q <= low[read_slot];
        high_q <= high[read_slot];
    end
    assign data = {5'd0,high_q,low_q};
    always_ff @(posedge clk) begin
        sound <= 0;
        committed <= 0;
        if (restart) begin
            wr <= 0;
            addr <= 0;
            frame <= 0;
            debug0 <= 0;
            debug1 <= 0;
        end else if (publish) begin
            committed <= 1;
            frame <= next_frame;
            sound <= next_sound;
            debug0 <= next_debug0;
            debug1 <= next_debug1;
            wr <= 1;
            addr <= 0;
        end else if (wr) begin
            wr <= addr != 63;
            addr <= addr + 1'b1;
        end
    end
endmodule
