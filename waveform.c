/* waveform.c
 * -----------------------------------------------------------------------
 * Analysis functions for power quality waveform data.
 * Every function receives a pointer to the sample array and uses either
 * pointer arithmetic (p++) or a function-pointer accessor so that the
 * same generic code works for Phase A, B, or C without duplication.
 * ----------------------------------------------------------------------- */

#include "waveform.h"

#include <math.h>    /* sqrt, fabs */
#include <float.h>   /* DBL_MAX    */

/* -----------------------------------------------------------------------
 * Voltage accessor callbacks
 * These tiny functions let the generic analysis functions work on any
 * phase without knowing which field they are reading.
 * ----------------------------------------------------------------------- */
double get_phase_A(const WaveformSample *s) { return s->phase_A_voltage; }
double get_phase_B(const WaveformSample *s) { return s->phase_B_voltage; }
double get_phase_C(const WaveformSample *s) { return s->phase_C_voltage; }


/* -----------------------------------------------------------------------
 * compute_rms
 * RMS = sqrt( (1/N) * sum( v[i]^2 ) )
 *
 * Uses pointer arithmetic: the loop variable p walks from samples[0] to
 * samples[n-1] without ever using an integer index after the first step.
 * ----------------------------------------------------------------------- */
double compute_rms(const WaveformSample *samples, int n,
                   double (*get_voltage)(const WaveformSample *))
{
    double sum_sq = 0.0;
    const WaveformSample *p = samples;          /* pointer to first sample  */
    const WaveformSample *end = samples + n;    /* one past last sample     */

    while (p < end) {
        double v = get_voltage(p);
        sum_sq += v * v;
        p++;                                    /* pointer arithmetic       */
    }
    return sqrt(sum_sq / (double)n);
}



double compute_peak_to_peak(const WaveformSample *samples, int n,
                             double (*get_voltage)(const WaveformSample *))
{
    double v_max = -DBL_MAX;
    double v_min =  DBL_MAX;

    const WaveformSample *p   = samples;
    const WaveformSample *end = samples + n;

    while (p < end) {
        double v = get_voltage(p);
        if (v > v_max) v_max = v;
        if (v < v_min) v_min = v;
        p++;
    }
    return v_max - v_min;
}

double compute_dc_offset(const WaveformSample *samples, int n,
                         double (*get_voltage)(const WaveformSample *))
{
    double sum = 0.0;
    const WaveformSample *p   = samples;
    const WaveformSample *end = samples + n;

    while (p < end) {
        sum += get_voltage(p);
        p++;
    }
    return sum / (double)n;
}

double compute_std_dev(const WaveformSample *samples, int n,
                       double (*get_voltage)(const WaveformSample *),
                       double dc_offset)
{
    double sum_sq_diff = 0.0;
    const WaveformSample *p   = samples;
    const WaveformSample *end = samples + n;

    while (p < end) {
        double diff = get_voltage(p) - dc_offset;
        sum_sq_diff += diff * diff;
        p++;
    }
    return sqrt(sum_sq_diff / (double)n);
}


int count_clipped(const WaveformSample *samples, int n,
                  double (*get_voltage)(const WaveformSample *))
{
    int count = 0;
    const WaveformSample *p   = samples;
    const WaveformSample *end = samples + n;

    while (p < end) {
        if (fabs(get_voltage(p)) >= CLIP_THRESHOLD) {
            count++;
        }
        p++;
    }
    return count;
}



int check_compliance(double rms_voltage)
{
    return (rms_voltage >= V_MIN_COMPLIANT && rms_voltage <= V_MAX_COMPLIANT)
           ? 1 : 0;
}


PhaseMetrics analyse_phase(const WaveformSample *samples, int n,
                           double (*get_voltage)(const WaveformSample *))
{
    PhaseMetrics m;

    m.rms_voltage   = compute_rms(samples, n, get_voltage);
    m.peak_to_peak  = compute_peak_to_peak(samples, n, get_voltage);
    m.dc_offset     = compute_dc_offset(samples, n, get_voltage);
    m.std_dev       = compute_std_dev(samples, n, get_voltage, m.dc_offset);
    m.clipped_count = count_clipped(samples, n, get_voltage);
    m.compliant     = check_compliance(m.rms_voltage);

    /* Build bitwise status byte */
    m.status_flags = 0;
    if (m.clipped_count > 0)  m.status_flags |= CLIP_FLAG;
    if (!m.compliant)         m.status_flags |= TOL_FLAG;

    return m;
}


SystemMetrics analyse_system(const WaveformSample *samples, int n,
                              const PhaseMetrics *pa,
                              const PhaseMetrics *pb,
                              const PhaseMetrics *pc)
{
    SystemMetrics s;


    double freq_sum = 0.0;
    s.min_frequency = DBL_MAX;
    s.max_frequency = -DBL_MAX;


    double pf_sum = 0.0;
    s.min_power_factor = DBL_MAX;
    s.max_power_factor = -DBL_MAX;

    
    double thd_sum = 0.0;
    s.min_thd = DBL_MAX;
    s.max_thd = -DBL_MAX;

    const WaveformSample *p   = samples;
    const WaveformSample *end = samples + n;

    while (p < end) {
        freq_sum += p->frequency;
        if (p->frequency < s.min_frequency) s.min_frequency = p->frequency;
        if (p->frequency > s.max_frequency) s.max_frequency = p->frequency;

        pf_sum += p->power_factor;
        if (p->power_factor < s.min_power_factor) s.min_power_factor = p->power_factor;
        if (p->power_factor > s.max_power_factor) s.max_power_factor = p->power_factor;

        thd_sum += p->thd_percent;
        if (p->thd_percent < s.min_thd) s.min_thd = p->thd_percent;
        if (p->thd_percent > s.max_thd) s.max_thd = p->thd_percent;

        p++;
    }

    s.mean_frequency   = freq_sum  / (double)n;
    s.mean_power_factor = pf_sum   / (double)n;
    s.mean_thd          = thd_sum  / (double)n;

    s.total_clipped = pa->clipped_count + pb->clipped_count + pc->clipped_count;

    return s;
}
