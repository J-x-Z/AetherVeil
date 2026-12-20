// SPDX-License-Identifier: MIT
// Renders to a private Metal texture. No desktop window or screen capture.
#import "render.h"
int main(int argc,const char **argv){@autoreleasepool{
    if(argc<5){fprintf(stderr,"outputDir width height index(-1=all) [time yaw pitch zoom exposure density]\n");return 64;}
    NSError *err=nil;AVStudio *s=[[AVStudio alloc] initWithError:&err];if(!s){NSLog(@"%@",err);return 2;}
    NSInteger w=atoi(argv[2]), h=atoi(argv[3]);int pick=atoi(argv[4]);
    AVCanvas *c=[[AVCanvas alloc] initWithStudio:s width:w height:h];if(!c)return 3;
    for(int i=0;i<AVCount;i++)if(pick==-1||pick==i){@autoreleasepool{
        Inputs u;if(!still(&u,i,argc>5?atof(argv[5]):AVPhase[i]))return 4;
        if(argc>6)u.yaw=atof(argv[6]);if(argc>7)u.pitch=atof(argv[7]);if(argc>8)u.zoom=atof(argv[8]);
        if(argc>9)u.exposure=atof(argv[9]);if(argc>10)u.density=atof(argv[10]);
        NSData *png=[c png:u];if(!png)return 5;
        if(![png writeToFile:[@(argv[1]) stringByAppendingPathComponent:[AVKey[i] stringByAppendingString:@".png"]] atomically:YES])return 6;
        printf("%s GPU %.2fms\n",AVKey[i].UTF8String,c.lastGPUms);
    }}
    return 0;
}}
