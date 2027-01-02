#include <torch/extension.h>

#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include <string>
#include <optional>
#include "mandel_metal.h"

// Helper function to retrieve the MTLBuffer from torch::Tensor.
static inline id<MTLBuffer> getMTLBufferStorage(const torch::Tensor& tensor) {
    return __builtin_bit_cast(id<MTLBuffer>, tensor.storage().data());
}

torch::Tensor& dispatchMandelKernel(const torch::Tensor& fract_ints,
                                    torch::Tensor& dwells,
                                    int frac_bits,
                                    int maxIter,
                                    int bailout
                                    )
{

    @autoreleasepool {
        id<MTLDevice> device = MTLCreateSystemDefaultDevice();
        NSError *error = nil;

        int numThreads = dwells.numel(); // one debug strategy: divide by 2 to get tensor same shape
        int height = fract_ints.size(1);
        int width = fract_ints.size(2);
        int re_and_im = fract_ints.size(3);
        id<MTLLibrary> customKernelLibrary = [device newLibraryWithSource:[NSString stringWithUTF8String:CUSTOM_KERNEL]
                                                    options:nil
                                                    error:&error];
        TORCH_CHECK(customKernelLibrary, "Failed to create custom kernel library, error: ", error.localizedDescription.UTF8String);
        std::string kernel_name = std::string("mandel_kernel_") + 
                                   (fract_ints.scalar_type() == torch::kInt64 ? "int64" : "int32");

        id<MTLFunction> customMandelFunction = [customKernelLibrary newFunctionWithName:[NSString stringWithUTF8String:kernel_name.c_str()]];
        TORCH_CHECK(customMandelFunction, "Failed to create function state object for ", kernel_name.c_str(), "\nsource:\n", CUSTOM_KERNEL, "\n(end source)\n");

        id<MTLComputePipelineState> mandelPSO = [device newComputePipelineStateWithFunction:customMandelFunction error:&error];
        TORCH_CHECK(mandelPSO, error.localizedDescription.UTF8String);

        id<MTLCommandBuffer> commandBuffer = torch::mps::get_command_buffer();
        TORCH_CHECK(commandBuffer, "Failed to retrieve command buffer reference");

        dispatch_queue_t serialQueue = torch::mps::get_dispatch_queue();

        dispatch_sync(serialQueue, ^{
            id<MTLComputeCommandEncoder> computeEncoder = [commandBuffer computeCommandEncoder];
            TORCH_CHECK(computeEncoder, "Failed to create compute command encoder");

            [computeEncoder setComputePipelineState:mandelPSO];
            [computeEncoder setBuffer:getMTLBufferStorage(fract_ints) offset:fract_ints.storage_offset() * fract_ints.element_size() atIndex:0];
            [computeEncoder setBuffer:getMTLBufferStorage(dwells) offset:dwells.storage_offset() * dwells.element_size() atIndex:1];
            [computeEncoder setBytes:&frac_bits length:sizeof(int) atIndex:2];
            [computeEncoder setBytes:&maxIter length:sizeof(int) atIndex:3];
            [computeEncoder setBytes:&bailout length:sizeof(int) atIndex:4];

            // Calculate grid size and thread group size.
            MTLSize gridSize = MTLSizeMake(numThreads, 1, 1);
            NSUInteger threadGroupSize = mandelPSO.maxTotalThreadsPerThreadgroup;

            if (threadGroupSize > numThreads) {
                threadGroupSize = numThreads;
            }

            MTLSize threadgroupSize = MTLSizeMake(threadGroupSize, 1, 1);

            // Dispatch the compute command.
            [computeEncoder dispatchThreads:gridSize threadsPerThreadgroup:threadgroupSize];
            [computeEncoder endEncoding];

            torch::mps::commit();
        });
    }
    return dwells;
}


// C++ function for dispatching the Metal Mandel shader.
torch::Tensor mps_mandel(const torch::Tensor &fract_ints, int frac_bits, int max_iter, int bailout = 4) {
    // Ensure input tensors are MPS tensors and contiguous
    TORCH_CHECK(fract_ints.device().is_mps(), "fract_ints must be a MPS tensor");
    TORCH_CHECK(fract_ints.is_contiguous(), "fract_ints must be contiguous");

    // Prepare the output tensor with appropriate size: [batch, height, width, (debug: 2 for real and imag)]
    torch::Tensor dwells = torch::empty(
        {
            fract_ints.size(0), fract_ints.size(1), fract_ints.size(2) //,
            // fract_ints.size(3) 
            // uncomment this and a comma for debugging purposes. We can, for example,
            // stuff iterates of z in there and examine when something goes wrong
        }, 
        fract_ints.options()
    );

    // Dispatch the Mandel Kernel
    dispatchMandelKernel(fract_ints, dwells, frac_bits, max_iter, bailout);

    // Return the dwell values
    return dwells;
}

// Create Python bindings for the Objective-C++ code.
PYBIND11_MODULE(TORCH_EXTENSION_NAME, m) {
    m.def("metal_mandel", &mps_mandel, "Custom Metal Mandelbrot",
          py::arg("fract_ints"),
          py::arg("frac_bits"),
          py::arg("max_iter"),
          py::arg("bailout") = 4);
}