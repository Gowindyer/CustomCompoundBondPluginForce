/* -------------------------------------------------------------------------- *
 *                              OpenMMCustomCompoundBond                              *
 * -------------------------------------------------------------------------- */

#include "CustomCompoundBondCpuKernelFactory.h"
#include "CustomCompoundBondReferenceKernels.h"
#include "openmm/cpu/CpuPlatform.h"
#include "openmm/CustomCompoundBondPluginKernels.h"
#include "openmm/OpenMMException.h"
#include "openmm/Platform.h"
#include "openmm/internal/ContextImpl.h"

using namespace OpenMM;

#ifdef OPENMM_BUILDING_STATIC_LIBRARY
static void registerPlatforms() {
#else
extern "C" OPENMM_EXPORT void registerPlatforms() {
#endif
}

#ifdef OPENMM_BUILDING_STATIC_LIBRARY
static void registerKernelFactories() {
#else
extern "C" OPENMM_EXPORT void registerKernelFactories() {
#endif
    for (int i = 0; i < Platform::getNumPlatforms(); i++) {
        Platform& platform = Platform::getPlatform(i);
        if (dynamic_cast<CpuPlatform*>(&platform) != NULL) {
            CustomCompoundBondCpuKernelFactory* factory = new CustomCompoundBondCpuKernelFactory();
            platform.registerKernelFactory(CalcCustomCompoundBondPluginForceKernel::Name(), factory);
        }
    }
}

extern "C" OPENMM_EXPORT void registerCustomCompoundBondCpuKernelFactories() {
    registerKernelFactories();
}

KernelImpl* CustomCompoundBondCpuKernelFactory::createKernelImpl(std::string name, const Platform& platform, ContextImpl& context) const {
    if (name == CalcCustomCompoundBondPluginForceKernel::Name())
        return new CustomCompoundBondReferenceCalcCustomCompoundBondPluginForceKernel(name, platform);
    throw OpenMMException((std::string("Tried to create kernel with illegal kernel name '")+name+"'").c_str());
}
