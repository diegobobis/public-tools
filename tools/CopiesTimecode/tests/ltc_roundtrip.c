#include "ltc.h"
#include "Timeline.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
int main(void){
 int rates[]={44100,48000,96000};
 for(int r=0;r<3;r++){
 LTCEncoder*e=ltc_encoder_create(rates[r],30,LTC_TV_525_60,0);LTCDecoder*d=ltc_decoder_create(rates[r]/30,64);if(!e||!d)return 1;
 int decoded=0,saw2=0,saw4=0,sawReturn=0;ltc_off_t offset=0;
 for(int i=0;i<1060;i++){
 SMPTETimecode t={0};int f=i<1050?i:450+i-1050;t.secs=f/30;t.frame=f%30;ltc_encoder_set_timecode(e,&t);ltc_encoder_encode_frame(e);ltcsnd_sample_t *raw;int n=ltc_encoder_get_bufferptr(e,&raw,1);float samples[4096];if(n>4096)return 2;
 for(int j=0;j<n;j++)samples[j]=(raw[j]-128)/127.f*.35f;
 ltc_decoder_write_float(d,samples,n,offset);offset+=n;LTCFrameExt out;
 while(ltc_decoder_read(d,&out)==1){SMPTETimecode got;ltc_frame_to_time(&got,&out.ltc,0);int ff=got.secs*30+got.frame;float v=copiesAtFrame(ff);decoded++;if(ff==300&&fabs(v-.2)<1e-6)saw2=1;if(ff==600&&fabs(v-.4)<1e-6)saw4=1;if(i>1050&&ff>=450&&ff<460&&fabs(v-.2)<1e-6)sawReturn=1;}
 }ltc_decoder_free(d);ltc_encoder_free(e);if(decoded<1040||!saw2||!saw4||!sawReturn)return 3;printf("PASS: %d Hz, %d frames decoded, cue boundaries and backward seek\n",rates[r],decoded);
 }return 0;}
