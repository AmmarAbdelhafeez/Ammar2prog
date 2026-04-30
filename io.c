#include "io.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int load_csv(const char *filepath, WaveformSample **out_samples)
{
    *out_samples = NULL;
    FILE *fp = fopen(filepath, "r");
    if (!fp) { fprintf(stderr, "ERROR: cannot open file \"%s\"\n", filepath); return 0; }

    int capacity = 1024;
    WaveformSample *buf = (WaveformSample *)malloc((size_t)capacity * sizeof(WaveformSample));
    if (!buf) { fclose(fp); return 0; }

    char line[256];
    fgets(line, sizeof(line), fp);

    int count = 0;
    while (fgets(line, sizeof(line), fp)) {
        if (line[0] == '\n' || line[0] == '\r') continue;
        if (count >= capacity) {
            capacity *= 2;
            WaveformSample *tmp = (WaveformSample *)realloc(buf, (size_t)capacity * sizeof(WaveformSample));
            if (!tmp) { free(buf); fclose(fp); return 0; }
            buf = tmp;
        }
        WaveformSample *s = buf + count;
        int matched = sscanf(line, "%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf",
            &s->timestamp, &s->phase_A_voltage, &s->phase_B_voltage,
            &s->phase_C_voltage, &s->line_current, &s->frequency,
            &s->power_factor, &s->thd_percent);
        if (matched == 8) count++;
    }
    fclose(fp);
    if (count == 0) { free(buf); return 0; }
    *out_samples = buf;
    printf("Loaded %d samples from \"%s\"\n", count, filepath);
    return count;
}

static void report(FILE *out, const char *file, const PhaseMetrics *pa, const PhaseMetrics *pb, const PhaseMetrics *pc, const SystemMetrics *sys, int n)
{
    time_t now = time(NULL);
    char ts[64];
    strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S", localtime(&now));

    fprintf(out, "=====================================================\n");
    fprintf(out, "  POWER QUALITY REPORT\n");
    fprintf(out, "  Generated : %s\n", ts);
    fprintf(out, "  File      : %s  |  Samples: %d\n", file, n);
    fprintf(out, "=====================================================\n\n");

    const PhaseMetrics *phases[3] = {pa, pb, pc};
    char names[3] = {'A', 'B', 'C'};
    for (int i = 0; i < 3; i++) {
        const PhaseMetrics *m = phases[i];
        fprintf(out, "  Phase %c\n", names[i]);
        fprintf(out, "  RMS          : %.4f V\n",  m->rms_voltage);
        fprintf(out, "  Peak-to-peak : %.4f V\n",  m->peak_to_peak);
        fprintf(out, "  DC offset    : %.6f V\n",  m->dc_offset);
        fprintf(out, "  Std dev      : %.4f V\n",  m->std_dev);
        fprintf(out, "  Clipped      : %d\n",       m->clipped_count);
        fprintf(out, "  Status       : %s\n\n",     m->compliant ? "COMPLIANT" : "OUT OF TOLERANCE");
    }

    fprintf(out, "  Frequency    : %.4f Hz (%.4f - %.4f)\n", sys->mean_frequency, sys->min_frequency, sys->max_frequency);
    fprintf(out, "  Power Factor : %.4f (%.4f - %.4f)\n",    sys->mean_power_factor, sys->min_power_factor, sys->max_power_factor);
    fprintf(out, "  THD          : %.4f %% (%.4f - %.4f)\n", sys->mean_thd, sys->min_thd, sys->max_thd);
    fprintf(out, "  Total clipped: %d\n\n", sys->total_clipped);

    fprintf(out, "=====================================================\n");
    fprintf(out, "  %s\n", (!pa->compliant || !pb->compliant || !pc->compliant || sys->total_clipped > 0) ? "*** FAULTS DETECTED ***" : "ALL PHASES COMPLIANT");
    fprintf(out, "=====================================================\n");
}

int write_report(const char *output_path, const char *input_filename, const PhaseMetrics *pa, const PhaseMetrics *pb, const PhaseMetrics *pc, const SystemMetrics *sys, int n_samples)
{
    FILE *fp = fopen(output_path, "w");
    if (!fp) { fprintf(stderr, "ERROR: cannot write to \"%s\"\n", output_path); return 0; }
    report(fp, input_filename, pa, pb, pc, sys, n_samples);
    fclose(fp);
    printf("Report written to \"%s\"\n", output_path);
    return 1;
}

void print_report(const char *input_filename, const PhaseMetrics *pa, const PhaseMetrics *pb, const PhaseMetrics *pc, const SystemMetrics *sys, int n_samples)
{
    report(stdout, input_filename, pa, pb, pc, sys, n_samples);
}