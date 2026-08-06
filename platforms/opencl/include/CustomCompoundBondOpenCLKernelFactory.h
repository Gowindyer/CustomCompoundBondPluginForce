#ifndef OPENMM_CUSTOMCOMPOUNDBONDOPENCLKERNELFACTORY_H_
#define OPENMM_CUSTOMCOMPOUNDBONDOPENCLKERNELFACTORY_H_

/* -------------------------------------------------------------------------- *
 *                              OpenMMCustomCompoundBond                              *
 * -------------------------------------------------------------------------- */

#include "openmm/KernelFactory.h"

namespace OpenMM {

class CustomCompoundBondOpenCLKernelFactory : public KernelFactory {
public:
    KernelImpl* createKernelImpl(std::string name, const Platform& platform, ContextImpl& context) const;
};

} // namespace OpenMM

#endif /*OPENMM_CUSTOMCOMPOUNDBONDOPENCLKERNELFACTORY_H_*/
