static uint8_t flash_spi_byte(uint8_t x){
    uint8_t r=0;
    for(unsigned i=0;i<8;i++){
        drive(B,0,x&128);drive(A,0,1);
        r=(r<<1)|((IN(A)>>4)&1);
        drive(A,0,0);x<<=1;
    }
    return r;
}
static void flash_power(void){
    output(A,6,0);delay(3);
    output(A,5,1);output(A,0,0);output(B,0,0);mode(A,4,1);
}
static void flash_off(void){
    drive(A,5,0);drive(A,6,1);
}
