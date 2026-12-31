// The diagnostic ports are also the simulator's observation interface.
// Unconnected instrumentation is pruned from the MiSTer build.
module vault_core(
    input logic clk, clk_audio, async_reset, double_request,
    input logic [7:0] pad,
`ifdef VAULT_M2
    input logic downloading, ld_wr,
    input logic [26:0] ld_addr,
    input logic [7:0] ld_data,
    output logic [31:0] cycles, fault,
    output logic loaded, armed, committed,
`endif
    output logic ce, de, hs, vs, tick, doubled,
    output logic [23:0] rgb,
    output logic signed [15:0] left, right,
    output logic sample,
    output logic [5:0] fired,
    output logic overflow, late, missed,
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
    // Async assertion, synchronous deassertion in each domain. The audio
    // receiver stays cleared while the source toggle registers settle.
    logic [1:0] game_reset;
    logic [3:0] audio_reset;
    always_ff @(posedge clk or posedge async_reset)
        if (async_reset) game_reset <= '1;
        else game_reset <= {game_reset[0],1'b0};
`ifdef VAULT_M2
    // The registered loader flag holds the audio path silent during a load.
    wire mute = async_reset | !loaded;
    wire reset = game_reset[1] | !loaded;
`else
    wire mute = async_reset;
    wire reset = game_reset[1];
`endif
    always_ff @(posedge clk_audio or posedge mute)
        if (mute) audio_reset <= '1;
        else audio_reset <= {audio_reset[2:0],1'b0};
    wire [8:0] x,y;
    wire [2:0] phase;
    wire repeat_line;
    vault_raster raster(.*);
    logic [11:0] overflow_bcd;
    logic running;
    logic [5:0] events;
    wire [23:0] pixel;
`ifdef VAULT_M2
    wire [31:0] debug0, debug1;
    vault_soc soc(.reset(game_reset[1]), .*);
    assign {alive,diagnostic,paused,cooldown,py,px} = debug0[27:0];
    assign action = debug1[7:0];
`else
    vault_game game(.*);
`endif
    vault_video video(.rgb(pixel), .pal_wr(1'b0), .pal_addr(8'b0), .pal_data(24'b0), .*);
    vault_audio audio(.clk(clk_audio), .reset(audio_reset[3]), .*);
    always_ff @(posedge clk) begin
        if (reset) begin
            running <= 0;
            missed <= 0;
            overflow_bcd <= 0;
            events <= 0;
        end else begin
            if (late) missed <= 1;
`ifdef VAULT_M2
            if (committed) running <= 1;
`else
            if (tick) running <= 1;
`endif
            events <= events ^ sound;
            if (overflow) begin
                if (overflow_bcd[3:0] == 9) begin
                    overflow_bcd[3:0] <= 0;
                    if (overflow_bcd[7:4] == 9) begin
                        overflow_bcd[7:4] <= 0;
                        overflow_bcd[11:8] <= overflow_bcd[11:8] == 9 ? 4'd0 : overflow_bcd[11:8]+1'b1;
                    end else overflow_bcd[7:4] <= overflow_bcd[7:4]+1'b1;
                end else overflow_bcd[3:0] <= overflow_bcd[3:0]+1'b1;
            end
        end
        if (phase == (doubled ? 3'd3 : 3'd7))
            rgb <= running && !reset ? pixel : 24'd0;
    end
endmodule
