/* Bootstrap build without lifted SPU workloads. The PPU and RSX paths remain
 * active so the first run can reach SPURS and capture the exact runtime job
 * images under SPU_DUMP_MISS. */

void gt6_spu_register_all(void) {}
void gt6_spu_register_pm_clean(void) {}
void gt6_spu_register_jobs(void) {}
