/* -------------------------------------------------------------------------- *
 *                              OpenMMCustomCompoundBond                              *
 * -------------------------------------------------------------------------- */

#include "CustomCompoundBondCudaKernelFactory.h"
#include "CommonCustomCompoundBondPluginKernels.h"
#include "openmm/cuda/CudaContext.h"
#include "openmm/cuda/CudaPlatform.h"
#include "openmm/CustomCompoundBondPluginKernels.h"
#include "openmm/OpenMMException.h"
#include "openmm/Platform.h"
#include "openmm/internal/ContextImpl.h"
#include "openmm/internal/windowsExport.h"
#include <exception>

using namespace OpenMM;

extern "C" OPENMM_EXPORT void registerPlatforms() {
}

extern "C" OPENMM_EXPORT void registerKernelFactories() {
    try {
        Platform& platform = Platform::getPlatformByName("CUDA");
        CustomCompoundBondCudaKernelFactory* factory = new CustomCompoundBondCudaKernelFactory();
        platform.registerKernelFactory(CalcCustomCompoundBondPluginForceKernel::Name(), factory);
    }
    catch (std::exception ex) {
        // Ignore.
    }
}

extern "C" OPENMM_EXPORT void registerCustomCompoundBondCudaKernelFactories() {
    try {
        Platform::getPlatformByName("CUDA");
    }
    catch (...) {
        Platform::registerPlatform(new CudaPlatform());
    }
    registerKernelFactories();
}

KernelImpl* CustomCompoundBondCudaKernelFactory::createKernelImpl(std::string name, const Platform& platform, ContextImpl& context) const {
    CudaPlatform::PlatformData& data = *static_cast<CudaPlatform::PlatformData*>(context.getPlatformData());
    CudaContext& cu = *data.contexts[0];
    if (name == CalcCustomCompoundBondPluginForceKernel::Name()) {
        if (data.contexts.size() > 1)
            return new CommonParallelCalcCustomCompoundBondPluginForceKernel(name, platform, cu, context.getSystem());
        return new CommonCalcCustomCompoundBondPluginForceKernel(name, platform, cu, context.getSystem());
    }
    throw OpenMMException((std::string("Tried to create kernel with illegal kernel name '")+name+"'").c_str());
}
