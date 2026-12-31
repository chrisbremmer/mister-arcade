// A common test clock lets the two independent units run at maximum speed.
module bench(
    input logic clk, reset, double_request, input logic [5:0] events,
    output logic [8:0] x, y, output logic [2:0] phase,
    output logic doubled, repeat_line, tick, ce, de, hs, vs,
    output logic sample, output logic [5:0] fired,
    output logic signed [15:0] left, right
);
    vault_raster raster(.*);
    vault_audio audio(.*);
endmodule
