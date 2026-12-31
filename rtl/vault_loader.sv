// One 48 KiB program store. The host is its only writer. An attempted
// reload discards the previous image even if the new download fails.
module vault_loader(
    input logic clk, reset,
    input logic downloading, ld_wr,
    input logic [26:0] ld_addr,
    input logic [7:0] ld_data,
    input logic [13:0] read_addr,
    output logic [31:0] instruction,
    output logic [15:0] image_bytes,
    output logic loaded, invalid
);
    // Reflected CRC-32 as in zlib, omitting the CRC field at bytes 28..31.
    function automatic [31:0] update_crc(input [31:0] seed, input [7:0] octet);
        integer i;
        reg [31:0] c;
        begin
            c = seed ^ {24'd0, octet};
            for (i = 0; i < 8; i = i + 1)
                c = (c >> 1) ^ (c[0] ? 32'hedb88320 : 32'd0);
            update_crc = c;
        end
    endfunction

    logic busy, failed;
    logic [15:0] count;
    logic [31:0] crc, expected_crc;
    logic [23:0] partial;
    // Accept a write on the first asserted downloading cycle too.
    wire [15:0] index = busy ? count : 16'd0;
    wire [31:0] word_in = {ld_data, partial};
    wire [31:0] seed = busy ? crc : 32'hffffffff;
    wire payload = index >= 32;
    wire ordered = ld_addr == {11'd0, index};
    wire in_bounds = !payload || index < image_bytes + 16'd32;
    wire accept = downloading && ld_wr && !reset && !(busy && failed)
                && ordered && in_bounds;

    logic [31:0] code [0:12287];
    wire [13:0] write_addr = index[15:2] - 14'd8;
    // Avoid out-of-range RAM addresses, including on invalid fetches.
    always_ff @(posedge clk) begin
        if (accept && payload && index[1:0] == 3)
            code[write_addr] <= word_in;
        else if (read_addr < 12288)
            instruction <= code[read_addr];
    end

    // FPGA power-up state. Ordinary game reset preserves a verified image.
    initial begin
        busy = 0;
        loaded = 0;
        invalid = 0;
        image_bytes = 0;
    end
    always @(posedge clk) begin
        busy <= downloading;
        if (downloading) begin
            loaded <= 0;
            invalid <= 0;
            if (!busy) begin
                count <= 0;
                crc <= 32'hffffffff;
                failed <= 0;
                image_bytes <= 0;
            end
            if (reset || (ld_wr && !accept)) failed <= 1;
            if (accept) begin
                count <= index + 1'b1;
                partial <= word_in[31:8];
                if (index < 28 || payload)
                    crc <= update_crc(seed,ld_data);
                // Header words are little endian. Build ID is opaque.
                case (index)
                    3:  if (word_in != 32'h31465645) failed <= 1;
                    7:  if (word_in != 1) failed <= 1;
                    11: if (word_in == 0 || word_in > 49152 || |word_in[1:0])
                            failed <= 1;
                        else image_bytes <= word_in[15:0];
                    15: if (word_in != 16384) failed <= 1;
                    23,27: if (word_in != 0) failed <= 1;
                    31: expected_crc <= word_in;
                    default: ;
                endcase
            end
        end else if (busy) begin
            if (reset || failed || count != image_bytes + 16'd32 ||
                image_bytes == 0 || expected_crc != ~crc)
                invalid <= 1;
            else
                loaded <= 1;
        end
    end
endmodule
