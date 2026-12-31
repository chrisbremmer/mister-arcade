// The Ember Vault: temporary frame controller on the sprite/audio write ports.
// All game state advances during vertical blank. The scanout never waits on it.
module vault_game(
    input  logic clk, reset, tick,
    input  logic [7:0] pad,
    input  logic [11:0] overflow_bcd,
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
    typedef enum logic [3:0] {
        IDLE, DECIDE, MOVE, PROBE, READ_TILE, CHECK_TILE, COMMIT,
        WALK, TARGET, EMIT, WRITE
    } stage_t;
    stage_t stage;

    // Position uses an eight-bit fraction. A normal step is 1.5 pixels
    // along an axis or 272/256 on each diagonal axis.
    logic [16:0] pos_x, next_x;
    logic [15:0] pos_y, next_y;
    assign px = pos_x[16:8];
    assign py = pos_y[15:8];

    logic [3:0] prev_buttons, direction, facing;
    logic [11:0] faults;
    wire [3:0] press = pad[7:4] & ~prev_buttons;
    wire [3:0] held = {pad[3] & ~pad[2], pad[2] & ~pad[3],
                       pad[1] & ~pad[0], pad[0] & ~pad[1]};
    logic [2:0] swing_queue, dash_queue, dash;
    logic [4:0] swing;
    assign action = {dash,swing};
    logic [1:0] freeze;
    logic [5:0] events;
    logic [4:0] stride;
    logic moved, look_left;
    logic [8:0] trail1_x, trail2_x;
    logic [7:0] trail1_y, trail2_y;
    wire diagonal = |direction[3:2] && |direction[1:0];
    wire [10:0] speed = dash != 0 ? (diagonal ? 11'd1086 : 11'd1536)
                                  : (diagonal ? 11'd272 : 11'd384);

    // A single synchronous tile ROM serves four corners of an 8x6 footprint.
    // Resolve X then Y for wall sliding. Even a dash moves at most six pixels
    // per axis, less than the width of one solid tile. A solid outer border
    // keeps these candidate coordinates inside the 320 x 240 map.
    logic [3:0] solid [0:1199];
    initial $readmemh("solid.hex", solid);
    logic vertical, blocked, solid_q;
    logic [1:0] corner;
    wire [5:0] probe_x = 6'((next_x[16:8] + (corner[0] ? 9'd3 : -9'd4)) >> 3);
    wire [4:0] probe_y = 5'((next_y[15:8] + (corner[1] ? 8'd1 : -8'd4)) >> 3);
    logic [10:0] tile_addr;
    always_ff @(posedge clk) solid_q <= solid[tile_addr][0];

    function automatic [8:0] gem_x(input [1:0] n);
        case (n)
            0: gem_x = 9'd100;
            1: gem_x = 9'd220;
            default: gem_x = 9'd160;
        endcase
    endfunction
    function automatic [7:0] gem_y(input [1:0] n);
        gem_y = n == 2 ? 8'd66 : 8'd104;
    endfunction

    // Test one crystal per cycle at the single damage frame. In diagonal
    // directions the two projections are scaled by sqrt(2).
    logic [1:0] gem;
    logic [2:0] cracked;
    logic [6:0] respawn [0:2];
    logic [3:0] flash [0:2];
    logic [3:0] burst;
    logic [8:0] burst_x;
    logic [7:0] burst_y;
    wire signed [10:0] dx = $signed({2'b00,gem_x(gem)}) - $signed({2'b00,px});
    wire signed [10:0] dy = $signed({3'b000,gem_y(gem)}) - $signed({3'b000,py});
    wire signed [10:0] along_x = facing[1] ? -dx : dx;
    wire signed [10:0] along_y = facing[3] ? -dy : dy;
    wire slant = |facing[3:2] && |facing[1:0];
    wire signed [10:0] fwd = slant ? along_x + along_y :
                              |facing[1:0] ? along_x : along_y;
    wire signed [10:0] side = slant ? along_x - along_y :
                               |facing[1:0] ? dy : dx;
    wire in_reach = fwd >= 0 && fwd <= (slant ? 11'sd51 : 11'sd36)
                 && side >= (slant ? -11'sd24 : -11'sd17)
                 && side <= (slant ?  11'sd24 :  11'sd17);

    assign wr = stage == WRITE;
    integer k;
    always_ff @(posedge clk) begin
        sound <= 0;
        if (reset) begin
            stage <= IDLE;
            prev_buttons <= pad[7:4];
            paused <= 0;
            faults <= 0;
            diagnostic <= 0;
            pos_x <= {9'd160,8'b0};
            pos_y <= {8'd162,8'b0};
            frame <= 0;
            direction <= 0;
            facing <= 4'b1000;
            look_left <= 0;
            swing_queue <= 0;
            dash_queue <= 0;
            dash <= 0;
            swing <= 0;
            cooldown <= 0;
            freeze <= 0;
            stride <= 0;
            events <= 0;
            alive <= 3'b111;
            cracked <= 0;
            burst <= 0;
            burst_x <= 0;
            burst_y <= 0;
            addr <= 0;
            tile_addr <= 0;
            trail1_x <= 0;
            trail1_y <= 0;
            trail2_x <= 0;
            trail2_y <= 0;
            for (k = 0; k < 3; k = k + 1) begin
                respawn[k] <= 0;
                flash[k] <= 0;
            end
        end else case (stage)
            IDLE: if (tick) begin
                prev_buttons <= pad[7:4];
                faults <= overflow_bcd;
                if (press[3]) diagnostic <= ~diagnostic;
                if (press[2]) paused <= ~paused;
                events <= 0;
                if (paused || press[2]) begin
                    swing_queue <= 0;
                    dash_queue <= 0;
                    stage <= EMIT;
                end else begin
                    direction <= held;
                    if (press[0]) swing_queue <= 4;
                    if (press[1]) dash_queue <= 4;
                    if (freeze != 0) begin
                        freeze <= freeze - 1'b1;
                        stage <= EMIT;
                    end else stage <= DECIDE;
                end
            end
            DECIDE: begin
                frame <= frame + 1'b1;
                if (swing_queue != 0) swing_queue <= swing_queue - 1'b1;
                if (dash_queue != 0) dash_queue <= dash_queue - 1'b1;
                if (cooldown != 0) cooldown <= cooldown - 1'b1;
                if (burst != 0) burst <= burst - 1'b1;
                trail1_x <= px;
                trail1_y <= py;
                trail2_x <= trail1_x;
                trail2_y <= trail1_y;
                if (swing > 1) begin
                    swing <= swing - 1'b1;
                end else if (dash > 1) begin
                    dash <= dash - 1'b1;
                    direction <= facing;
                end else begin
                    dash <= 0;
                    swing <= 0;
                    if (direction != 0) facing <= direction;
                    if (|direction[1:0]) look_left <= direction[1];
                    if (dash_queue != 0 && cooldown <= 1) begin
                        dash_queue <= 0;
                        dash <= 6;
                        cooldown <= 36;
                        if (direction == 0) direction <= facing;
                        events[3] <= 1;
                    end else if (swing_queue != 0) begin
                        swing_queue <= 0;
                        swing <= 18;
                        events[1] <= 1;
                    end
                end
                vertical <= 0;
                moved <= 0;
                stage <= MOVE;
            end
            MOVE: begin
                next_x <= pos_x;
                next_y <= pos_y;
                if (!vertical) begin
                    if (direction[0]) next_x <= pos_x + {6'd0,speed};
                    if (direction[1]) next_x <= pos_x - {6'd0,speed};
                end else begin
                    if (direction[2]) next_y <= pos_y + {5'd0,speed};
                    if (direction[3]) next_y <= pos_y - {5'd0,speed};
                end
                blocked <= 0;
                corner <= 0;
                stage <= swing != 0 || direction == 0 ? WALK : PROBE;
            end
            PROBE: begin
                tile_addr <= {1'b0,probe_y,5'b0} + {3'b0,probe_y,3'b0}
                           + {5'd0,probe_x};
                stage <= READ_TILE;
            end
            READ_TILE: stage <= CHECK_TILE;
            CHECK_TILE: begin
                if (solid_q) blocked <= 1;
                corner <= corner + 1'b1;
                stage <= corner == 3 ? COMMIT : PROBE;
            end
            COMMIT: begin
                if (!blocked) begin
                    pos_x <= next_x;
                    pos_y <= next_y;
                    if (next_x != pos_x || next_y != pos_y) moved <= 1;
                end
                vertical <= 1;
                stage <= vertical ? WALK : MOVE;
            end
            WALK: begin
                if (moved && dash == 0) begin
                    stride <= stride == 24 ? 5'd1 : stride + 1'b1;
                    if (stride == 5 || stride == 17) events[0] <= 1;
                end else stride <= 0;
                gem <= 0;
                stage <= TARGET;
            end
            TARGET: begin
                if (flash[gem] != 0) flash[gem] <= flash[gem] - 1'b1;
                if (!alive[gem]) begin
                    respawn[gem] <= respawn[gem] - 1'b1;
                    if (respawn[gem] == 1) begin
                        alive[gem] <= 1;
                        flash[gem] <= 5;
                        events[5] <= 1;
                    end
                end else if (swing == 14 && in_reach) begin
                    freeze <= 2;
                    events[2] <= 1;
                    flash[gem] <= 4;
                    cracked[gem] <= ~cracked[gem];
                    if (cracked[gem]) begin
                        alive[gem] <= 0;
                        respawn[gem] <= 120;
                        events[4] <= 1;
                    end
                    burst <= 12;
                    burst_x <= gem_x(gem);
                    burst_y <= gem_y(gem);
                end
                if (gem == 2) stage <= EMIT;
                else gem <= gem + 1'b1;
            end
            EMIT: begin
                sound <= events;
                addr <= 0;
                stage <= WRITE;
            end
            WRITE: begin
                if (addr == 63) stage <= IDLE;
                else addr <= addr + 1'b1;
            end
            default: stage <= IDLE;
        endcase
    end

    // Each 32x32 pose uses four consecutive 16x16 sprites. Mirror both
    // the quadrant order and the texels. Smaller slot numbers win ties.
    function automatic [39:0] sprite(
        input [9:0] x, input [8:0] y, input [7:0] image, input [3:0] bank,
        input fx, input fy, input above
    );
        sprite = {5'b0,1'b1,above,fy,fx,bank,image,y,x};
    endfunction
    function automatic [39:0] pose(
        input [1:0] quadrant, input [9:0] x, input [8:0] y,
        input [7:0] base, input [3:0] bank, input fx, input fy
    );
        pose = sprite(x + (quadrant[0] ? 10'd16 : 10'd0),
                      y + (quadrant[1] ? 9'd16 : 9'd0),
                      base + {6'd0,(quadrant ^ {fy,fx})}, bank, fx, fy, 0);
    endfunction

    wire [9:0] hero_x = {1'b0,px} - 10'd16;
    wire [8:0] hero_y = {1'b0,py} - 9'd30;
    wire [7:0] walk_pose = stride <= 6 ? 8'd8 : stride <= 12 ? 8'd12 :
                            stride <= 18 ? 8'd16 : 8'd20;
    wire [7:0] hero_pose = dash != 0 ? 8'd32 :
                          swing >= 15 ? 8'd24 : swing != 0 ? 8'd28 :
                          stride != 0 ? walk_pose : frame[5] ? 8'd4 : 8'd0;
    wire [7:0] arc = slant ? 8'd56 : |facing[1:0] ? 8'd48 : 8'd52;
    wire [9:0] arc_x = hero_x + (facing[0] ? 10'd14 : facing[1] ? -10'd14 : 10'd0);
    wire [8:0] arc_y = hero_y + 9'd2 + (facing[2] ? 9'd14 : facing[3] ? -9'd14 : 9'd0);
    wire [1:0] id = addr[1:0];
    wire [9:0] gx = {1'b0,gem_x(id)} - 10'd8;
    wire [8:0] gy = {1'b0,gem_y(id)} - 9'd15;
    wire [4:0] spread = (5'd13 - {1'b0,burst}) << 1;
    wire [9:0] spark_x = {1'b0,burst_x} - 10'd8;
    wire [8:0] spark_y = {1'b0,burst_y} - 9'd16;

    wire [7:0] meter = 8'd70 - (({2'b0,cooldown} + 8'd3) >> 2);

    always_comb begin
        data = 0;
        case (addr)
            0,1,2,3: if (burst != 0) begin
                data = sprite(spark_x + (addr[0] ? {5'b0,spread} : -{5'b0,spread}),
                              spark_y + (addr[1] ? {5'b0,spread[4:1]} : -{4'b0,spread}),
                              addr[1] ? 8'd45 : 8'd46,12,addr[0],0,1);
            end
            4,5,6,7: if (swing >= 9 && swing <= 14)
                data = pose(id,arc_x,arc_y,arc,12,facing[1],facing[2]);
            8,9,10,11: data = pose(id,hero_x,hero_y,hero_pose,8,look_left,0);
            12,13,14: begin
                data = sprite(gx,gy,!alive[id] ? 8'd43 :
                              cracked[id] ? 8'd42 : frame[4] ? 8'd41 : 8'd40,
                              flash[id] != 0 ? 4'd11 : 4'd10,0,0,0);
            end
            16,17,18,19: if (dash != 0)
                data = pose(id,{1'b0,trail1_x}-10'd16,{1'b0,trail1_y}-9'd30,
                            32,9,look_left,0);
            20,21,22,23: if (dash != 0 && dash < 6)
                data = pose(id,{1'b0,trail2_x}-10'd16,{1'b0,trail2_y}-9'd30,
                            32,9,look_left,0);
            24,25,26: if (alive[id]) data = sprite(gx,gy+9'd7,44,12,0,0,0);
            27: data = sprite(hero_x+10'd8,hero_y+9'd22,44,12,0,0,0);
            28: if (dash != 0)
                data = sprite({1'b0,trail1_x}-10'd8,{1'b0,trail1_y}-9'd8,47,12,0,0,0);
            // The training room keeps all three hearts charged.
            30: data = sprite(5,4,60,13,0,0,1);
            31: data = sprite(19,4,60,13,0,0,1);
            32: data = sprite(33,4,60,13,0,0,1);
            33: data = sprite(50,4,meter,13,0,0,1);
            34: if (paused) data = sprite(152,8,71,13,0,0,1);
            35: if (diagnostic) data = sprite(284,4,8'd72+{4'd0,faults[11:8]},13,0,0,1);
            36: if (diagnostic) data = sprite(292,4,8'd72+{4'd0,faults[7:4]},13,0,0,1);
            37: if (diagnostic) data = sprite(300,4,8'd72+{4'd0,faults[3:0]},13,0,0,1);
            default: data = 0;
        endcase
    end
endmodule
