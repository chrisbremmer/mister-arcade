// All logic runs at 50 MHz. Each logical pixel lasts 8 clocks, or 4 when
// doubling lines. Descriptors and palette entries are updated in vblank.
module vault_video (
    input  logic clk, reset,
    input  logic [8:0] x, y,
    input  logic [2:0] phase,
    input  logic doubled,
    input  logic [15:0] frame,
    input  logic wr,
    input  logic [5:0] addr,
    input  logic [39:0] data,
    input  logic pal_wr,
    input  logic [7:0] pal_addr,
    input  logic [23:0] pal_data,
    output logic [23:0] rgb,
    output logic overflow, late
);
    logic [15:0] tilemap [0:1199];
    logic [3:0] tiles [0:16383];
    logic [3:0] sprites [0:65535];
    logic [23:0] palette [0:255];
    initial begin
        $readmemh("map.hex", tilemap);
        $readmemh("tiles.hex", tiles);
        $readmemh("sprites.hex", sprites);
        $readmemh("palette.hex", palette);
    end

    // Descriptor layout: signed X[9:0], signed Y[18:10], image[26:19],
    // palette[30:27], flip X/Y, above foreground, enable. Resetting just
    // the enables leaves the data array available for RAM inference.
    logic [33:0] objects [0:63];
    logic [63:0] enabled;
    always_ff @(posedge clk) begin
        if (reset) enabled <= 0;
        else if (wr) begin
            enabled[addr] <= data[34];
            objects[addr] <= data[33:0];
        end
    end

    // Prepare row N+1 while displaying row N. The two banks share a
    // simple dual-port memory. Row 0 is constructed during logical row 261.
    wire start_line = (x == 0 && phase == 0);
    logic [8:0] previous_y, target_y;
    logic [8:0] ready_y [0:1];
    wire new_row = start_line && (!doubled || y != previous_y);
    wire [8:0] next_y = (y == 261) ? 9'd0 : y + 9'd1;

    // 320 clear + 128 scan + 16 * (1 fetch + 16 pixels) + 1 drain
    // = 721 clocks, out of at least 398 * 4 available per physical line.
    typedef enum logic [2:0] {IDLE, CLEAR, FETCH, CHECK, POP, DRAW} state_t;
    state_t state;
    logic [8:0] clear_x;
    logic [5:0] slot;
    logic [4:0] count;
    logic [3:0] column;
    logic [33:0] candidate, stack [0:15], sprite;

    // Modulo subtraction between a nonnegative line and a signed 9-bit
    // top coordinate maps only in-bounds rows to 0..15. X may be -15..319.
    wire [8:0] delta_y = target_y - candidate[18:10];
    wire intersects = (delta_y < 16) &&
                      (candidate[9:0] < 320 || candidate[9:0] > 1008);

    always_ff @(posedge clk) begin
        if (state == FETCH && enabled[slot]) candidate <= objects[slot];
        if (state == CHECK && enabled[slot] && intersects && count < 16)
            stack[count[3:0]] <= candidate;
        if (state == POP && count != 0)
            sprite <= stack[count[3:0] - 4'd1];
    end

    always_ff @(posedge clk) begin
        overflow <= 0;
        late <= 0;
        if (reset) begin
            state <= IDLE;
            previous_y <= 9'h1ff;
            ready_y[0] <= 9'h1ff;
            ready_y[1] <= 9'h1ff;
        end else if (new_row) begin
            previous_y <= y;
            late <= (state != IDLE);
            if (y < 239 || y == 261) begin
                target_y <= next_y;
                ready_y[next_y[0]] <= 9'h1ff;
                clear_x <= 0;
                slot <= 0;
                count <= 0;
                state <= CLEAR;
            end else state <= IDLE;
        end else begin
            case (state)
                CLEAR: begin
                    clear_x <= clear_x + 1'b1;
                    if (clear_x == 319) state <= FETCH;
                end
                FETCH: state <= CHECK;
                CHECK: begin
                    // Select in ascending order. Draw in reverse order so
                    // the lowest numbered opaque sprite wins at each X.
                    if (enabled[slot] && intersects) begin
                        if (count < 16) count <= count + 1'b1;
                        else overflow <= 1;
                    end
                    slot <= slot + 1'b1;
                    if (slot == 63 || (enabled[slot] && intersects && count == 16))
                        state <= POP;
                    else state <= FETCH;
                end
                POP: begin
                    if (count != 0) begin
                        count <= count - 1'b1;
                        column <= 0;
                        state <= DRAW;
                    end else begin
                        ready_y[target_y[0]] <= target_y;
                        state <= IDLE;
                    end
                end
                DRAW: begin
                    column <= column + 1'b1;
                    if (column == 15) state <= POP;
                end
                default: state <= IDLE;
            endcase
        end
    end

    // Sprite ROM reads take one clock. Delay the clipped destination
    // and attributes alongside the read, including the final column.
    wire [9:0] dst_x = sprite[9:0] + {6'd0, column};
    wire [3:0] sy = (target_y[3:0] - sprite[13:10]) ^ {4{sprite[32]}};
    wire [3:0] sx = column ^ {4{sprite[31]}};
    logic [3:0] ink;
    logic [4:0] attributes;
    logic [9:0] dst;
    logic pending;
    always_ff @(posedge clk) begin
        pending <= !reset && !new_row && state == DRAW && dst_x < 320;
        if (state == DRAW) begin
            ink <= sprites[{sprite[26:19], sy, sx}];
            attributes <= {sprite[33], sprite[30:27]};
            dst <= {target_y[0], dst_x[8:0]};
        end
    end

    logic [8:0] lines [0:1023];
    logic [8:0] obj;
    wire visible = x < 320 && y < 240;
    wire row_ready = ready_y[y[0]] == y;
    wire clearing = state == CLEAR;
    wire [9:0] write_at = clearing ? {target_y[0],clear_x} : dst;
    wire [8:0] write_pixel = clearing ? 9'd0 : {attributes,ink};
    always_ff @(posedge clk) begin
        if (!reset && (clearing || (pending && ink != 0)))
            lines[write_at] <= write_pixel;
        if (visible && row_ready && phase == 0)
            obj <= lines[{y[0],x}];
    end

    // Three synchronous reads complete before the earliest pixel strobe.
    // Hold RGB through the remaining phases in normal mode.
    logic primed;
    logic [15:0] tile;
    logic [3:0] texel;
    logic [23:0] color;
    wire [10:0] map_addr = {1'b0,y[7:3],5'd0}
                         + {3'b0,y[7:3],3'd0} + {5'd0,x[8:3]};
    wire [2:0] tx = x[2:0] ^ {3{tile[12]}};
    wire [2:0] ty = y[2:0] ^ {3{tile[13]}};
    wire [1:0] animated = (!tile[11] && texel[3:2] == 3)
                        ? texel[1:0] + frame[4:3] : texel[1:0];
    wire [7:0] background = {tile[11:8],texel[3:2],animated};
    wire use_obj = row_ready && obj[3:0] != 0 &&
                   (obj[8] || !tile[14] || texel == 0);
    wire [7:0] index = use_obj ? obj[7:0] : background;
    // Raster timing continues across a game reset. Discard any partial
    // pixel when reset ends after phase 0.
    always_ff @(posedge clk) begin
        if (reset) primed <= 0;
        else if (visible && phase == 0) primed <= 1;
        if (!reset && visible && phase == 0) tile <= tilemap[map_addr];
        if (primed && visible && phase == 1) texel <= tiles[{tile[7:0],ty,tx}];
        if (primed && visible && phase == 2) color <= palette[index];
        if (!reset && pal_wr) palette[pal_addr] <= pal_data;
    end
    assign rgb = (!reset && primed && visible) ? color : 24'd0;
endmodule
