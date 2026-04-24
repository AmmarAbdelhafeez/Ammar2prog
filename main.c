/* main.c
 * -----------------------------------------------------------------------
 * Power Quality Waveform Analyser
 * UGMFGT-15-1 | University of the West of England | 2025-26
 *
 * Entry point only. Handles command-line arguments, orchestrates calls
 * to io.c and waveform.c, manages the lifecycle of the sample buffer,
 * and ensures all dynamically allocated memory is freed before exit.
 *
 * Usage:
 *   ./power_quality_analyser <path_to_csv>
 *
 * Example:
 *   ./power_quality_analyser power_quality_log.csv
 * ----------------------------------------------------------------------- */

#include <stdio.h>
#include <stdlib.h>

#include "waveform.h"
#include "io.h"

int main(int argc, char *argv[])
{
    /* ------------------------------------------------------------------ */
    /* 1. Validate command-line arguments                                  */
    /* ------------------------------------------------------------------ */
    if (argc != 2) {
        fprintf(stderr,
            "Usage: %s <path_to_csv>\n"
            "Example: %s power_quality_log.csv\n",
            argv[0], argv[0]);
        return EXIT_FAILURE;
    }

    const char *input_path  = argv[1];
    const char *output_path = "results.txt";

    /* ------------------------------------------------------------------ */
    /* 2. Load CSV into a dynamically allocated sample array               */
    /* ------------------------------------------------------------------ */
    WaveformSample *samples = NULL;
    int n = load_csv(input_path, &samples);

    if (n == 0 || samples == NULL) {
        /* load_csv already printed an error message */
        return EXIT_FAILURE;
    }

    /* ------------------------------------------------------------------ */
    /* 3. Run per-phase analysis                                           */
    /*                                                                     */
    /* The same generic functions in waveform.c serve all three phases.    */
    /* We pass a different accessor callback (get_phase_A/B/C) each time  */
    /* instead of copying the analysis logic three times.                  */
    /* ------------------------------------------------------------------ */
    PhaseMetrics phase_A = analyse_phase(samples, n, get_phase_A);
    PhaseMetrics phase_B = analyse_phase(samples, n, get_phase_B);
    PhaseMetrics phase_C = analyse_phase(samples, n, get_phase_C);

    /* ------------------------------------------------------------------ */
    /* 4. Compute system-wide metrics                                      */
    /* ------------------------------------------------------------------ */
    SystemMetrics system = analyse_system(samples, n,
                                          &phase_A, &phase_B, &phase_C);

    /* ------------------------------------------------------------------ */
    /* 5. Output results                                                   */
    /* ------------------------------------------------------------------ */

    /* Print to console so the user sees results immediately */
    printf("\n");
    print_report(input_path, &phase_A, &phase_B, &phase_C, &system, n);

    /* Write to file for submission / archiving */
    printf("\n");
    int ok = write_report(output_path, input_path,
                          &phase_A, &phase_B, &phase_C, &system, n);

    /* ------------------------------------------------------------------ */
    /* 6. Free all dynamically allocated memory before exit               */
    /* ------------------------------------------------------------------ */
    free(samples);
    samples = NULL;   /* defensive: prevent accidental use-after-free     */

    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
