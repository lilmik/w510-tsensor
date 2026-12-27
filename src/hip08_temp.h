/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef HIP08_TEMP_H
#define HIP08_TEMP_H
/* W510 1.11 IMU: function at image offset 0x178a8, argument 3 = 1.
 * Inputs are paired in hardware order. Match signed integer truncation.
 * Reject bad samples rather than reusing a previous sensor value. */
#define W510_B_DATA 0x903460d4ULL
#define W510_A_DATA 0x940160d4ULL
#define W510_A_TRIM 0x903860d8ULL
#define W510_B_TRIM 0x903860dcULL

static inline int w510_decode(unsigned int data, unsigned int trim, int *deg)
{
	int low = trim & 1023;
	int high = (trim >> 15) & 1023;
	int raw = data & 1023;
	int t;

	if (!(data & (1U << 31)))
		return -EAGAIN;
	if (data == ~0U || trim == ~0U || !raw || raw == 1023)
		return -EIO;
	if (low && high && low != high)
		t = 25 + (raw - low) * 80 / (high - low);
	else if (low && !high)
		t = 25 + (raw - low) * 165 / 785;
	else if (high && !low)
		t = 105 + (raw - high) * 165 / 785;
	else
		t = (raw - 109) * 165 / 798 - 40;
	if (t < -40 || t > 125)
		return -ERANGE;
	*deg = t;
	return 0;
}

static inline int w510_package(unsigned int b, unsigned int a,
			      unsigned int bt, unsigned int at, long *mc)
{
	int tb, ta, err;

	err = w510_decode(b, bt, &tb);
	if (err)
		return err;
	err = w510_decode(a, at, &ta);
	if (err)
		return err;
	*mc = (long)(tb > ta ? tb : ta) * 1000;
	return 0;
}
#endif
