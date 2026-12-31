// One toggle per event type per 60 Hz tick. Each bit crosses independently.
// The source cannot retrigger within the 512-cycle sample window.
module vault_audio(
    input logic clk, reset,
    input logic [5:0] events,
    output logic sample,
    output logic [5:0] fired,
    output logic signed [15:0] left, right
);
    (* preserve *) logic [5:0] meta, synced;
    logic [5:0] previous;
    logic [8:0] divider;
    wire [5:0] pending = synced ^ previous;
    wire strobe = &divider;

    always_ff @(posedge clk) begin
        if (reset) begin
            meta <= 0; synced <= 0; previous <= 0; divider <= 0;
            sample <= 0; fired <= 0;
        end else begin
            meta <= events;
            synced <= meta;
            divider <= divider + 1'b1;
            sample <= strobe;
            fired <= strobe ? pending : 6'd0;
            if (strobe) previous <= synced;
        end
    end

    vault_voices voices(.*);
endmodule

module vault_voices(
    input logic clk, reset, strobe,
    input logic [5:0] pending,
    output logic signed [15:0] left, right
);
    // Four independent phase/envelope generators. In each voice, a stronger
    // event replaces the tail of a weaker one. Peak sum is below 24,576.
    logic [23:0] pulse, bass, wind, bell;
    logic [19:0] p_inc, b_inc, w_inc, t_inc;
    logic [15:0] p_env, b_env, w_env, t_env;
    logic [15:0] noise;
    wire [23:0] next_wind = wind + {4'd0,w_inc};
    logic [3:0] chime;
    always_comb begin
        case (bell[23:20])
            0,8: chime = 8;
            1,4: chime = 14;
            2: chime = 15;
            3: chime = 13;
            5: chime = 10;
            6,7: chime = 9;
            9,12: chime = 2;
            10: chime = 1;
            11: chime = 3;
            13: chime = 6;
            default: chime = 7;
        endcase
    end
    wire [7:0] tri_value = bass[23] ? ~bass[22:15] : bass[22:15];
    wire signed [15:0] pv = $signed({4'b0,p_env[15:4]});
    wire signed [15:0] pulse_mix = pulse[23:22] == 0 ? pv : -(pv >>> 2);
    wire signed [15:0] bass_mix = ($signed({8'b0,tri_value}) - 16'sd128) * $signed({10'd0,b_env[15:10]});
    wire signed [15:0] wind_mix = $signed(noise[15:9]) * $signed({9'd0,w_env[15:9]});
    wire signed [15:0] bell_mix = ($signed({12'b0,chime}) - 16'sd8) * $signed({7'd0,t_env[15:7]});
    always_ff @(posedge clk) begin
        if (reset) begin
            left <= 0; right <= 0;
            pulse <= 0; bass <= 0; wind <= 0; bell <= 0;
            p_inc <= 0; b_inc <= 0; w_inc <= 0; t_inc <= 0;
            p_env <= 0; b_env <= 0; w_env <= 0; t_env <= 0;
            noise <= 16'hace1;
        end else if (strobe) begin
            left <= pulse_mix + bass_mix + wind_mix + (bell_mix >>> 1);
            right <= (pulse_mix >>> 1) + bass_mix + (wind_mix >>> 1) + bell_mix;
            pulse <= pulse + {4'd0,p_inc};
            bass <= bass + {4'd0,b_inc};
            wind <= next_wind;
            bell <= bell + {4'd0,t_inc};
            if (wind[20] != next_wind[20])
                noise <= {noise[14:0],noise[15]^noise[13]^noise[12]^noise[10]};
            if (p_inc > 20'd30000) p_inc <= p_inc - 20'd36;
            if (b_inc > 20'd17000) b_inc <= b_inc - 20'd12;
            if (w_inc > 20'd20000) w_inc <= w_inc - 20'd45;
            if (t_inc < 20'd600000) t_inc <= t_inc + 20'd3;
            p_env <= p_env > 16'd30 ? p_env - 16'd30 : 16'd0;
            b_env <= b_env > 16'd13 ? b_env - 16'd13 : 16'd0;
            w_env <= w_env > 16'd17 ? w_env - 16'd17 : 16'd0;
            t_env <= t_env > 16'd4 ? t_env - 16'd4 : 16'd0;
            // step, swing, contact, dash, shatter, regrow
            if (pending[0] || pending[2]) begin
                bass <= 0;
                b_env <= pending[2] ? 16'd60000 : 16'd16000;
                b_inc <= pending[2] ? 20'd59000 : 20'd34000;
            end
            if (pending[1] || pending[3] || pending[4]) begin
                wind <= 0;
                w_inc <= pending[4] ? 20'd412000 : pending[3] ? 20'd177000 : 20'd118000;
                w_env <= pending[4] ? 16'd45000 : pending[3] ? 16'd56000 : 16'd32000;
            end
            if (pending[1] || pending[2]) begin
                pulse <= 0;
                p_env <= pending[2] ? 16'd54000 : 16'd23000;
                p_inc <= pending[2] ? 20'd165000 : 20'd88000;
            end
            if (pending[4] || pending[5]) begin
                bell <= 0;
                t_env <= pending[4] ? 16'd64000 : 16'd42000;
                t_inc <= pending[4] ? 20'd363000 : 20'd211000;
            end
        end
    end
endmodule
