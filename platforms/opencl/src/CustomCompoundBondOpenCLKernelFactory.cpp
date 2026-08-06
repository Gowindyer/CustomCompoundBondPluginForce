/* -------------------------------------------------------------------------- *
 *                              OpenMMCustomCompoundBond                              *
 * -------------------------------------------------------------------------- */

#include "CustomCompoundBondOpenCLKernelFactory.h"
#include "CommonCustomCompoundBondPluginKernels.h"
#include "openmm/opencl/OpenCLContext.h"
#include "openmm/opencl/OpenCLPlatform.h"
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
        Platform& platform = Platform::getPlatformByName("OpenCL");
        CustomCompoundBondOpenCLKernelFactory* factory = new CustomCompoundBondOpenCLKernelFactory();
        platform.registerKernelFactory(CalcCustomCompoundBondPluginForceKernel::Name(), factory);
    }
    catch (std::exception ex) {
        // Ignore.
    }
}

extern "C" OPENMM_EXPORT void registerCustomCompoundBondOpenCLKernelFactories() {
    try {
        Platform::getPlatformByName("OpenCL");
    }
    catch (...) {
        if (!OpenCLPlatform::isPlatformSupported())
            return;
        Platform::registerPlatform(new OpenCLPlatform());
    }
    registerKernelFactories();
}

KernelImpl* CustomCompoundBondOpenCLKernelFactory::createKernelImpl(std::string name, const Platform& platform, ContextImpl& context) const {
    OpenCLPlatform::PlatformData& data = *static_cast<OpenCLPlatform::PlatformData*>(context.getPlatformData());
    OpenCLContext& cl = *data.contexts[0];
    if (name == CalcCustomCompoundBondPluginForceKernel::Name()) {
        if (data.contexts.size() > 1)
            return new CommonParallelCalcCustomCompoundBondPluginForceKernel(name, platform, cl, context.getSystem());
        return new CommonCalcCustomCompoundBondPluginForceKernel(name, platform, cl, context.getSystem());
    }
    throw OpenMMException((std::string("Tried to create kernel with illegal kernel name '")+name+"'").c_str());
}
