// SPDX-License-Identifier: MIT
#import <AVFoundation/AVFoundation.h>
#import "render.h"
#include <unistd.h>
int main(int argc,const char **argv){@autoreleasepool{
    if(argc!=2 && argc!=4)return 64;
    int first=argc==4?atoi(argv[2]):0, end=argc==4?first+1:AVLumenCount;
    if(first<0||end>AVCount)return 64;
    setbuf(stdout,NULL);
    NSError *err=nil;
    AVStudio *s=[[AVStudio alloc] initWithError:&err];if(!s){NSLog(@"%@",err);return 2;}
    const int W=1920,H=1080,fps=30,duration=argc==4?atoi(argv[3]):4;
    AVCanvas *canvas=[[AVCanvas alloc] initWithStudio:s width:W height:H];if(!canvas)return 3;
    NSURL *url=[NSURL fileURLWithPath:@(argv[1])];
    AVAssetWriter *writer=[[AVAssetWriter alloc] initWithURL:url fileType:AVFileTypeMPEG4 error:&err];
    if(!writer){NSLog(@"%@",err);return 4;}
    writer.shouldOptimizeForNetworkUse=YES;
    NSDictionary *settings=@{AVVideoCodecKey:AVVideoCodecTypeH264,AVVideoWidthKey:@(W),AVVideoHeightKey:@(H),
      AVVideoColorPropertiesKey:@{AVVideoColorPrimariesKey:AVVideoColorPrimaries_ITU_R_709_2,AVVideoTransferFunctionKey:AVVideoTransferFunction_ITU_R_709_2,AVVideoYCbCrMatrixKey:AVVideoYCbCrMatrix_ITU_R_709_2},
      AVVideoCompressionPropertiesKey:@{AVVideoAverageBitRateKey:@(13200000),AVVideoMaxKeyFrameIntervalKey:@(fps*duration),AVVideoExpectedSourceFrameRateKey:@(fps),AVVideoProfileLevelKey:AVVideoProfileLevelH264HighAutoLevel}};
    AVAssetWriterInput *input=[AVAssetWriterInput assetWriterInputWithMediaType:AVMediaTypeVideo outputSettings:settings];
    AVAssetWriterInputPixelBufferAdaptor *adapter=[AVAssetWriterInputPixelBufferAdaptor assetWriterInputPixelBufferAdaptorWithAssetWriterInput:input sourcePixelBufferAttributes:@{(id)kCVPixelBufferPixelFormatTypeKey:@(kCVPixelFormatType_32BGRA),(id)kCVPixelBufferWidthKey:@(W),(id)kCVPixelBufferHeightKey:@(H)}];
    if(![writer canAddInput:input])return 5;[writer addInput:input];
    if(![writer startWriting]){NSLog(@"%@",writer.error);return 6;}
    [writer startSessionAtSourceTime:kCMTimeZero];
    for(int i=first;i<end;i++){
        for(int j=0;j<duration*fps;j++){@autoreleasepool{
            Inputs u;
            double t=(double)j/fps;
            if(!still(&u,i,fmod(AVPhase[i]+t,120)))return 7;
            u.density=1.42;
            NSData *raw=[canvas readback:u];if(!raw)return 8;
            while(!input.readyForMoreMediaData){if(writer.status!=AVAssetWriterStatusWriting){NSLog(@"%@",writer.error);return 9;}usleep(1600);}
            CVPixelBufferRef pixel=NULL;
            if(CVPixelBufferPoolCreatePixelBuffer(NULL,adapter.pixelBufferPool,&pixel)!=kCVReturnSuccess)return 10;
            CVPixelBufferLockBaseAddress(pixel,0);unsigned char *dest=CVPixelBufferGetBaseAddress(pixel);
            for(int row=0;row<H;row++)memcpy(dest+row*CVPixelBufferGetBytesPerRow(pixel),(const uint8_t *)raw.bytes+row*W*4,W*4);
            CVPixelBufferUnlockBaseAddress(pixel,0);
            BOOL ok=[adapter appendPixelBuffer:pixel withPresentationTime:CMTimeMake((int64_t)(i-first)*duration*fps+j,fps)];CVPixelBufferRelease(pixel);
            if(!ok){NSLog(@"%@",writer.error);return 11;}
        }}
        printf("Rendered %s\n",AVEnglish[i].UTF8String);
    }
    [writer endSessionAtSourceTime:CMTimeMake((end-first)*duration,1)];[input markAsFinished];
    dispatch_semaphore_t semaphore=dispatch_semaphore_create(0);
    [writer finishWritingWithCompletionHandler:^{dispatch_semaphore_signal(semaphore);}];
    dispatch_semaphore_wait(semaphore,DISPATCH_TIME_FOREVER);
    if(writer.status!=AVAssetWriterStatusCompleted){NSLog(@"%@",writer.error);return 12;}
    AVURLAsset *asset=[AVURLAsset URLAssetWithURL:url options:@{AVURLAssetPreferPreciseDurationAndTimingKey:@YES}];
    AVAssetTrack *track=[asset tracksWithMediaType:AVMediaTypeVideo].firstObject;
    NSLog(@"Duration %.3f, %g×%g at %.3f",CMTimeGetSeconds(asset.duration),track.naturalSize.width,track.naturalSize.height,track.nominalFrameRate);
    return track&&fabs(CMTimeGetSeconds(asset.duration)-(end-first)*duration)<.01?0:13;
}}
