#include "chromatic.h"
#include "modal.h"

/* Inner below an outer share of 3/5: exp. PRD 0011 test 1, inner strikes 0.14-0.48, outer 0.70-0.98 (0.5 missed one
 * at 0.51). */
#define SIN_ON 0.4226f   /* sin 25 degrees: one octave up or down past it */
#define SIN_OFF 0.3420f  /* sin 20 degrees: back to the base octave below it */
#define COS_HOLD 0.3420f /* cos 70 degrees: from here on its side or upside down, the octave holds */

/* The inner sensor also sees a touch on "A" (touch.c, level_of): take the centre signal off. */
int chromatic_inner(const struct touch_pad *t)
{
    int inner = t->inner > t->center ? t->inner - t->center : 0, outer = t->o_prev + t->o_next;
    return 5 * outer < 3 * (outer + inner);
}

/* The tilt toward the player is -X (exp. PRD 0011, test 2). Its sine is -x / |g|, so no angle is needed. */
int chromatic_tilt(int octave, const float g[3])
{
    float n = m_sqrt(g[0] * g[0] + g[1] * g[1] + g[2] * g[2]), s = -g[0];
    if (g[2] < COS_HOLD * n)
        return octave;
    if ((octave > 0 && s < SIN_OFF * n) || (octave < 0 && s > -SIN_OFF * n))
        octave = 0;
    if (octave == 0)
        octave = s > SIN_ON * n ? 1 : s < -SIN_ON * n ? -1 : 0;
    return octave;
}

float chromatic_tilt_deg(const float g[3])
{
    return m_atan2_deg(-g[0], m_sqrt(g[1] * g[1] + g[2] * g[2]));
}
