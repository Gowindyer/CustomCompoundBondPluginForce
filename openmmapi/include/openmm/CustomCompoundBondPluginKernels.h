#ifndef CUSTOMCOMPOUNDBOND_OPENMM_KERNELS_H_
#define CUSTOMCOMPOUNDBOND_OPENMM_KERNELS_H_

/* -------------------------------------------------------------------------- *
 *                              OpenMMCustomCompoundBond                              *
 * -------------------------------------------------------------------------- */

#include "openmm/CustomCompoundBondPluginForce.h"
#include "openmm/KernelImpl.h"
#include "openmm/Platform.h"
#include "openmm/System.h"
#include <string>

namespace OpenMM {

/**
 * This kernel is invoked by CustomCompoundBondPluginForce to calculate the forces acting on the system and the energy of the system.
 */
class CalcCustomCompoundBondPluginForceKernel : public KernelImpl {
public:
    static std::string Name() {
        return "CalcCustomCompoundBondPluginForce";
    }
    CalcCustomCompoundBondPluginForceKernel(std::string name, const Platform& platform) : KernelImpl(name, platform) {
    }
    virtual void initialize(const System& system, const CustomCompoundBondPluginForce& force) = 0;
    virtual double execute(ContextImpl& context, bool includeForces, bool includeEnergy) = 0;
    virtual void copyParametersToContext(ContextImpl& context, const CustomCompoundBondPluginForce& force) = 0;
};

} // namespace OpenMM

#endif /*CUSTOMCOMPOUNDBOND_OPENMM_KERNELS_H_*/
