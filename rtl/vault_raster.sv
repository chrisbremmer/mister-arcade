// 50 MHz / (8 * 398 * 262) = 59.93709 Hz. Keep sync running through
// gameplay resets. Sample the requested line rate only at a frame boundary.
module vault_raster(
    input logic clk, double_request,
    output logic [8:0] x, y,
    output logic [2:0] phase,
    output logic doubled, repeat_line, tick, ce, de, hs, vs
);
    initial begin
        x = 0; y = 0; phase = 0; doubled = 0; repeat_line = 0;
    end
    assign tick = (x == 0 && y == 240 && !repeat_line && phase == 0);
    wire sample_pixel = (phase == (doubled ? 3'd3 : 3'd7));
    always @(posedge clk) begin
        ce <= sample_pixel;
        phase <= phase + 1'b1;
        if (sample_pixel) begin
            phase <= 0;
            de <= x < 320 && y < 240;
            hs <= x >= 330 && x < 360;
            vs <= y >= 245 && y < 248;
            x <= x + 1'b1;
            if (x == 397) begin
                x <= 0;
                repeat_line <= doubled && !repeat_line;
                if (!doubled || repeat_line) begin
                    y <= y + 1'b1;
                    if (y == 261) begin
                        y <= 0;
                        doubled <= double_request;
                    end
                end
            end
        end
    end
endmodule
