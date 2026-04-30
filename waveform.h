#ifndef WAVEFORM_H
#define WAVEFORM_H

#include <stdint.h>
/* the system values */
typedef struct {
    double timestamp;
    double phase_A_voltage;
    double phase_B_voltage;
    double phase_C_voltage;
    double line_current;
    double frequency;
    double power_factor;
    double thd_percent;
} WaveformSample;
/* values for one phase */
typedef struct {
    double  rms_voltage;
    double  peak_to_peak;
    double  dc_offset;
    double  std_dev;
    int     clipped_count;
    uint8_t status_flags;
    int     compliant;
} PhaseMetrics;
/*values for the entrie system */
typedef struct {
    double mean_frequency;
    double min_frequency;
    double max_frequency;
    double mean_power_factor;
    double min_power_factor;
    double max_power_factor;
    double mean_thd;
    double min_thd;
    double max_thd;
    int    total_clipped;
} SystemMetrics;

#define CLIP_FLAG        (1u << 0) /* switches on if clipping is detected */
#define TOL_FLAG         (1u << 1) /*wches on if the voltage is out of the tolerance*/
#define NOMINAL_VOLTAGE  230.0 /* target value in UK + - 10 % */
#define V_MIN_COMPLIANT  207.0
#define V_MAX_COMPLIANT  253.0
#define CLIP_THRESHOLD   324.9  /* sensor limit */

double get_phase_A(const WaveformSample *s);
double get_phase_B(const WaveformSample *s);
double get_phase_C(const WaveformSample *s);

double compute_rms(const WaveformSample *samples, int n, double (*get_voltage)(const WaveformSample *));
double compute_peak_to_peak(const WaveformSample *samples, int n, double (*get_voltage)(const WaveformSample *));
double compute_dc_offset(const WaveformSample *samples, int n, double (*get_voltage)(const WaveformSample *));
double compute_std_dev(const WaveformSample *samples, int n, double (*get_voltage)(const WaveformSample *), double dc_offset);
int    count_clipped(const WaveformSample *samples, int n, double (*get_voltage)(const WaveformSample *));
int    check_compliance(double rms_voltage);

PhaseMetrics  analyse_phase(const WaveformSample *samples, int n, double (*get_voltage)(const WaveformSample *));
SystemMetrics analyse_system(const WaveformSample *samples, int n, const PhaseMetrics *pa, const PhaseMetrics *pb, const PhaseMetrics *pc);

#endif