// Simulation only. The template's unclocked vendor lcell loop produces
// physical noise. Drive a fixed value for timing tests, never for synthesis.
`ifdef VERILATOR
module lfsr(output wire [63:0] rnd);
    assign rnd = 64'd0;
endmodule
`endif
