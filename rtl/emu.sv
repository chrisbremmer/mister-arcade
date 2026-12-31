// Original adapter for the pinned MiSTer emu port declaration.
// Keep the game core independent of the HPS protocol.
module emu (
    `include "sys/emu_ports.vh"
);
    localparam MENU = {
        "EmberVault;;",
        "J1,Attack,Dash,Pause,Diagnostics;",
        "jn,A,B,Start,Select;",
        "R[0],Reset;",
        "V,v1;"
    };
    wire [31:0] pad;
    wire [127:0] status;
    wire [1:0] buttons;
    wire forced, core_clk, locked;
    vault_clock pll(.refclk(CLK_50M), .video(core_clk), .locked(locked));
    wire restart = RESET | !locked | status[0] | buttons[1];
    hps_io #(.CONF_STR(MENU)) bridge (
        .clk_sys(core_clk), .HPS_BUS(HPS_BUS), .joystick_0(pad),
        .status(status), .buttons(buttons), .forced_scandoubler(forced),
        .status_menumask(16'd0), .EXT_BUS(), .gamma_bus()
    );
    // The shell samples this persistent diagnostic in the reference domain.
    wire missed;
    (* preserve *) reg [1:0] indicator = 2'b00;
    always @(posedge CLK_50M) indicator <= {indicator[0],missed};
    assign LED_USER = indicator[1];

    vault_core machine(
        .clk(core_clk), .clk_audio(CLK_AUDIO),
        .async_reset(restart), .missed(missed),
        .pad(pad[7:0]), .double_request(forced),
        .ce(CE_PIXEL), .de(VGA_DE), .hs(VGA_HS), .vs(VGA_VS),
        .rgb({VGA_R,VGA_G,VGA_B}), .left(AUDIO_L), .right(AUDIO_R)
    );
    assign CLK_VIDEO = core_clk;
    assign VIDEO_ARX = 13'd4;
    assign VIDEO_ARY = 13'd3;
    assign AUDIO_S = 1;
    assign AUDIO_MIX = 0;
    assign {VGA_SL,VGA_F1,VGA_SCALER,VGA_DISABLE} = '0;
    assign {HDMI_FREEZE,HDMI_BLACKOUT,HDMI_BOB_DEINT} = '0;
    assign {LED_DISK,LED_POWER,BUTTONS} = '0;
    assign USER_OUT = '1;
    assign ADC_BUS = 'z;
    assign {UART_RTS,UART_TXD,UART_DTR} = '0;
    assign {SD_SCK,SD_MOSI,SD_CS} = 'z;
    assign {DDRAM_CLK,DDRAM_BURSTCNT,DDRAM_ADDR,DDRAM_DIN,DDRAM_BE,DDRAM_RD,DDRAM_WE} = '0;
    assign {SDRAM_DQ,SDRAM_A,SDRAM_BA,SDRAM_CLK,SDRAM_CKE,SDRAM_DQML,
            SDRAM_DQMH,SDRAM_nWE,SDRAM_nCAS,SDRAM_nRAS,SDRAM_nCS} = 'z;
endmodule
