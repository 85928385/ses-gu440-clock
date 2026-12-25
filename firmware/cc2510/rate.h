// Rate expressed as sixteenths of a 26 MHz / 750 tick per displayed second.
// Limit each estimate to +/- 2%, reject relabelled times or implausible gaps.
static int16_t estimate(int16_t current, uint32_t local, uint32_t reference) {
    uint32_t magnitude;
    int32_t error,change;
    if(reference<21600UL || reference>7776000UL) return current;
    error=(int32_t)local-(int32_t)reference;
    magnitude=error<0 ? -error : error;
    if(magnitude>reference/50) return current;
    // Scale down both arguments before multiplication on an 8-bit CPU.
    while(magnitude>7000) { magnitude>>=1; reference>>=1; }
    change=(magnitude*(554667L+current)+reference/2)/reference;
    if(error<0) change=-change;
    change+=current;
    if(change>11093) return 11093;
    if(change< -11093) return -11093;
    return (int16_t)change;
}
