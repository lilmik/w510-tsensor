// SPDX-License-Identifier: GPL-2.0-only
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include "hip08_temp.h"

#define VALID (1U << 31)
#define TRIM(l,h) ((l) | ((h) << 15))

int main(void)
{
    int t;
    long mc = 0;
    assert(!w510_decode(VALID | 508, TRIM(411,795), &t) && t == 45);
    assert(!w510_decode(VALID | 520, TRIM(409,797), &t) && t == 47);
    assert(!w510_package(VALID | 520, VALID | 508, TRIM(409,797),
                         TRIM(411,795), &mc) && mc == 47000);
    assert(!w510_package(VALID | 508, VALID | 520, TRIM(411,795),
                         TRIM(409,797), &mc) && mc == 47000);
    assert(!w510_decode(VALID | 411, TRIM(411,0), &t) && t == 25);
    assert(!w510_decode(VALID | 795, TRIM(0,795), &t) && t == 105);
    assert(!w510_decode(VALID | 109, 0, &t) && t == -40);
    assert(!w510_decode(VALID | 907, TRIM(1,1), &t) && t == 125);
    assert(w510_decode(VALID | 1, 0, &t) == -ERANGE);
    assert(w510_decode(VALID, 0, &t) == -EIO);
    assert(w510_decode(~0U, 0, &t) == -EIO);
    assert(w510_decode(VALID | 510, ~0U, &t) == -EIO);
    assert(w510_package(0, VALID | 510, 0, 0, &mc) == -EAGAIN);
    assert(w510_package(VALID | 510, 0, 0, 0, &mc) == -EAGAIN);
    assert(mc == 47000);
    puts("PASS: calibration, maximum, invalid readings");
}
