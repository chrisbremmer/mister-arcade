// MiSTer connects CLK_VIDEO to the PLL-only inputs of its video switches.
// Preserve the shell SDC hierarchy for this clock and use a 1:1 ratio.
module vault_clock(input wire refclk, output wire video, locked);
    reg [3:0] startup = 4'hf;
    always @(posedge refclk) startup <= {startup[2:0],1'b0};
    vault_clock_stage pll_inst(.refclk(refclk), .reset(startup[3]), .video(video), .locked(locked));
endmodule

module vault_clock_stage(input wire refclk, reset, output wire video, locked);
    altera_pll #(
        .reference_clock_frequency("50.0 MHz"),
        .number_of_clocks(1),
        .output_clock_frequency0("50.0 MHz"),
        .operation_mode("direct"),
        .fractional_vco_multiplier("false")
    ) altera_pll_i (
        .refclk(refclk), .rst(reset), .fbclk(1'b0),
        .outclk(video), .locked(locked), .fboutclk()
    );
endmodule
