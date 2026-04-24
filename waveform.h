#ifndef WAVEFORM_H
#define WAVEFORM_H

#include <stdint.h>


typedef struct {
    double timestamp;        /* seconds — sample time from start           */
    double phase_A_voltage;  /* V  — instantaneous voltage, Phase A
    double phase_B_voltag;  /* V  — instantaneous voltage, Phase B
    double phase_C_voltage;  /* V  — instantaneous voltage, Phase C
    double line_current;     /* A  — line current magnitude
    double frequency;        /* Hz — instantaneous frequency estimate
    double power_factor;     /* dimensionless 0-1
    double thd_percent;      /* %  — total harmonic distortion
} WaveformSample;

/* -----------------------------------------------------------------------
 * PhaseMetrics
 * All computed metrics for a single phase, plus bitwise status flags.
 *
 * Status flag layout (uint8_t):
 *   bit 0  — CLIP_FLAG    : one or more clipped samples detected
 *   bit 1  — TOL_FLAG     : RMS voltage outside EN 50160 ±10% of 230 V
 * ----------------------------------------------------------------------- */
#define CLIP_FLAG  (1u << 0)   /* 0b00000001 */
#define TOL_FLAG   (1u << 1)   /* 0b00000010 */

typedef struct {
    double   rms_voltage;      /* V    — root-mean-square voltage          */
    double   peak_to_peak;     /* V    — max sample − min sample           */
    double   dc_offset;        /* V    — arithmetic mean of samples        */
    double   std_dev;          /* V    — standard deviation (Merit ext.)   */
    int      clipped_count;    /* #    — samples where |V| >= 324.9 V      */
    uint8_t  status_flags;     /* bits — CLIP_FLAG | TOL_FLAG              */
    int      compliant;        /* 1 = within EN 50160 tolerance, else 0    */
} PhaseMetrics;

/* -----------------------------------------------------------------------
 * SystemMetrics
 * Scalar metrics that apply across all phases / the whole dataset.
 * ----------------------------------------------------------------------- */
typedef struct {
    double mean_frequency;     /* Hz — mean over all 1000 rows             */
    double min_frequency;      /* Hz — lowest instantaneous frequency      */
    double max_frequency;      /* Hz — highest instantaneous frequency     */
    double mean_power_factor;  /* — mean over all rows                     */
    double min_power_factor;
    double max_power_factor;
    double mean_thd;           /* %  — mean THD over all rows              */
    double min_thd;
    double max_thd;
    int    total_clipped;      /* total clipped samples across all phases  */
} SystemMetrics;

/* -----------------------------------------------------------------------
 * Tolerance constants (EN 50160)
 * ----------------------------------------------------------------------- */
#define NOMINAL_VOLTAGE   230.0   /* V   */
#define TOLERANCE_PCT       0.10  /* ±10% */
#define V_MIN_COMPLIANT   (NOMINAL_VOLTAGE * (1.0 - TOLERANCE_PCT))  /* 207 V */
#define V_MAX_COMPLIANT   (NOMINAL_VOLTAGE * (1.0 + TOLERANCE_PCT))  /* 253 V */
#define CLIP_THRESHOLD    324.9   /* V   — sensor hard limit              */

/* -----------------------------------------------------------------------
 * Function declarations — implemented in waveform.c
 * All analysis functions receive a const pointer to the sample array and
 * operate via pointer arithmetic, keeping main.c clean.
 * ----------------------------------------------------------------------- */

/* Core per-phase calculations */
double compute_rms(const WaveformSample *samples, int n,
                   double (*get_voltage)(const WaveformSample *));

double compute_peak_to_peak(const WaveformSample *samples, int n,
                            double (*get_voltage)(const WaveformSample *));

double compute_dc_offset(const WaveformSample *samples, int n,
                         double (*get_voltage)(const WaveformSample *));

double compute_std_dev(const WaveformSample *samples, int n,
                       double (*get_voltage)(const WaveformSample *),
                       double dc_offset);

int    count_clipped(const WaveformSample *samples, int n,
                     double (*get_voltage)(const WaveformSample *));

int    check_compliance(double rms_voltage);

/* Voltage accessor callbacks — passed to the generic functions above */
double get_phase_A(const WaveformSample *s);
double get_phase_B(const WaveformSample *s);
double get_phase_C(const WaveformSample *s);

/* High-level aggregator */
PhaseMetrics analyse_phase(const WaveformSample *samples, int n,
                           double (*get_voltage)(const WaveformSample *));

SystemMetrics analyse_system(const WaveformSample *samples, int n,
                             const PhaseMetrics *pa,
                             const PhaseMetrics *pb,
                             const PhaseMetrics *pc);

#endif /* WAVEFORM_H */
