#ifndef IO_H
#define IO_H

#include "waveform.h"

int  load_csv(const char *filepath, WaveformSample **out_samples);
int  write_report(const char *output_path, const char *input_filename, const PhaseMetrics *pa, const PhaseMetrics *pb, const PhaseMetrics *pc, const SystemMetrics *sys, int n_samples);
void print_report(const char *input_filename, const PhaseMetrics *pa, const PhaseMetrics *pb, const PhaseMetrics *pc, const SystemMetrics *sys, int n_samples);

#endif