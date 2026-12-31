// Simulation only. A nominal 1:1 video clock replaces the vendor PLL.
module vault_clock(input wire refclk, output wire video, locked);
    assign video = refclk;
    assign locked = 1'b1;
endmodule

module bridge(
    input logic clk, audio, reset, file_select, io_select, strobe,
    input logic [15:0] value,
    output wire [8:0] x,
    output wire sprite_write,
    output wire [39:0] sprite_data,
    output wire [7:0] pad,
    output wire [31:0] fault,
    output wire loaded, armed, committed, downloading, indicator,
    output wire [26:0] address,
    output wire write_byte, wide, wait_io,
    output wire [7:0] byte_out
);
    wire [45:0] bus;
    assign bus[45:38] = 0;
    assign bus[35:33] = {file_select,io_select,strobe};
    assign bus[31:16] = value;
    assign wide = bus[32];
    assign wait_io = bus[37];

    emu dut(.CLK_50M(clk), .CLK_AUDIO(audio), .HPS_BUS(bus),
            .RESET(reset), .LED_USER(indicator));
    assign x = dut.machine.px;
    assign sprite_write = dut.machine.wr;
    assign sprite_data = dut.machine.data;
    assign pad = dut.pad[7:0];
    assign loaded = dut.machine.loaded;
    assign armed = dut.machine.armed;
    assign fault = dut.fault;
    assign committed = dut.machine.committed;
    assign downloading = dut.downloading;
    assign address = dut.ld_addr;
    assign write_byte = dut.ld_wr;
    assign byte_out = dut.ld_data;
endmodule
