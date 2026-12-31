// Mac interactive backend. Only the controller and sample calculations
// run here. The full replay backend exercises the actual clock crossings,
// scanline preparation and MiSTer-facing strobes independently.
module fast(
    input logic clk, clk_audio, reset, tick,
    input logic [5:0] pending,
    input logic [7:0] pad,
    output logic signed [15:0] left, right,
    output logic wr,
    output logic [5:0] addr,
    output logic [39:0] data,
    output logic [5:0] sound,
    output logic [8:0] px,
    output logic [7:0] py,
    output logic [5:0] cooldown,
    output logic paused, diagnostic,
    output logic [2:0] alive,
    output logic [15:0] frame,
    output logic [7:0] action
);
    vault_game game(.overflow_bcd(12'd0), .*);
    vault_voices voices(.clk(clk_audio), .strobe(1'b1), .*);
endmodule
