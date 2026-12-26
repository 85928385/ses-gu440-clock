// Days since 1970. Solar boundaries use the civil day of the gateway's UTC+8 terms.
static uint8_t sky_hour;
static uint8_t packed2(uint16_t a,uint16_t i){
    sky_seek(a+(i>>2));
    uint8_t b=nor_get();nor_end();
    return (b>>(2*(i&3)))&3;
}
static uint16_t term_day(uint8_t y,uint8_t t){
    return termBase[t]+packed2(0,24u*y+t);
}
static void pillar(uint8_t x,uint8_t label,uint8_t stem,uint8_t branch,uint8_t red_plane){
    if(red_plane){
        bar(x,86,1,12);side_char(label,x+1,86,1);bar(x+13,86,1,12);
    }else{
        side_char(23+stem%10,x+17,86,0);
        side_char(33+branch%12,x+29,86,0);
    }
}
static void moon_text(uint8_t v,uint8_t compact){
    uint8_t pct=light[v>60?120-v:v],i,k;
    uint8_t phase=v<5||v>=116?0:v<26?1:v<35?2:v<56?3:v<65?4:v<86?5:v<95?6:7;
    uint8_t x=compact?181:171;
    if(!compact){
        bar(137,18,22,12);side_char(15,159,18,1);side_char(112,171,18,1);bar(183,18,23,12);
        side_char(18,148,66,0);pair_digits(iso_week(today),163,67);side_char(19,180,66,0);
    }
    k=phase==0||phase==4||phase==7?2:3;
    for(i=0;i<k;i++)side_char(moonChars[3*phase+i],x-6*k+12*i,34,0);
    if(pct==100)small_digit(1,x-18,50);
    else x-=4;
    pair_digits(pct%100,x-10,50);
    bar(x+7,50,3,3);bar(x+13,57,3,3);
    for(i=0;i<8;i++)dot(x+15-i,51+i);
}
static void almanac(uint8_t plane){
    uint16_t day=today,d=day-10957u,n,idx;
    uint8_t y=0,t=0,yr,mo,dy,h,delta;
    if(!valid||day<10957u||day>47481u)return;
    while(d>=(n=365u+(!(y&3)))){d-=n;++y;}
    while(t<24 && term_day(y,t)<=d)++t;
    uint8_t compact=month_mode()==8;
    if(compact){month_grid(plane);if(!plane)bar(148,0,1,104);}
    if(!plane){
        uint8_t cycle=lunar_cycle(day,compact?1:2);
        if(!compact){glyph_y=0;calendar(day);}
        else {glyph_y=17;left=158;number(20);glyph(y/10);glyph(y%10);glyph(10);}
        idx=moon_index;
        int16_t age=24*(int16_t)(moon_day-1)+sky_hour-6*packed2(MOON_OFF,idx)-3;
        int16_t span=24*(29+(lunations[idx]>>5))+6*((int16_t)packed2(MOON_OFF,idx+1)-packed2(MOON_OFF,idx));
        if(age<0)age+=span;
        if(!compact || !(active[13]&32))moon_text((uint8_t)(((uint32_t)age*120+span/2)/span),compact);
        if(!compact && festival==255){
        side_char(23+cycle%10,76,66,0);side_char(33+cycle%12,88,66,0);
        side_char(45+cycle%12,100,66,0);side_char(20,112,66,0);
        }
    }else{
        bar(compact?152:6,81,compact?58:200,1);
        if(festival!=255){
            uint8_t x=compact?169:88,b=compact?86:66;
            side_char(festChars[festival],x,b,1);side_char(festChars[festival+1],x+12,b,1);
        }
    }
    if(compact && !(active[13]&32)){

        if(plane && festival==255){
            side_char(18,158,87,0);pair_digits(iso_week(day),173,88);side_char(19,190,87,0);
        }
        return;
    }
    if(active[13]&32){
        uint8_t current=t && term_day(y,t-1)==d;
        if(current)--t;
        delta=t==24?n-d+term_day(y+1,0):term_day(y,t)-d;
        if(t==24)t=0;
        if(compact){
            if(plane){
                side_char(termChars[2*t],169,35,0);side_char(termChars[2*t+1],181,35,0);
                if(festival==255){side_char(18,158,87,0);pair_digits(iso_week(day),173,88);side_char(19,190,87,0);}
            }else{
                if(current){side_char(60,169,50,0);side_char(0,181,50,0);}
                else{side_char(58,158,50,0);pair_digits(delta,174,51);side_char(59,192,50,0);}
            }
        }else if(plane){
            side_char(termChars[2*t],current?35:21,86,0);side_char(termChars[2*t+1],current?47:33,86,0);
            bar(89,90,116u*(d+1)/n,5);
        }else{
            side_char(current?60:58,6,86,0);
            if(current)side_char(0,18,86,0);
            else{pair_digits(delta,49,87);side_char(59,66,86,0);}
            bar(89,87,116,1);bar(89,97,116,1);
        }
    }else{
        yr=(y+16-(t<3))%60;
        mo=((t+1)/2+10)%12;
        dy=(day+17u)%60;h=((sky_hour+1)/2)%12;
        pillar(6,20,yr,yr,plane);
        pillar(59,15,yr%5*2+2+mo,mo+2,plane);
        pillar(112,0,dy,dy,plane);
        pillar(165,57,dy%5*2+h,h,plane);
    }
}
