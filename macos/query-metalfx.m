// MIT. Hardware/API capability query only; not a frame-generation benchmark.
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#import <MetalFX/MetalFX.h>
int main(void) {
    @autoreleasepool {
        id<MTLDevice> device = MTLCreateSystemDefaultDevice();
        if (!device) return 1;
        printf("device=%s\n", device.name.UTF8String);
        printf("spatial=%d\n", [MTLFXSpatialScalerDescriptor supportsDevice:device]);
        printf("temporal=%d\n", [MTLFXTemporalScalerDescriptor supportsDevice:device]);
        if (@available(macOS 26.0, *))
            printf("frameInterpolation=%d\n", [MTLFXFrameInterpolatorDescriptor supportsDevice:device]);
        else printf("frameInterpolation=0\n");
    }
    return 0;
}
