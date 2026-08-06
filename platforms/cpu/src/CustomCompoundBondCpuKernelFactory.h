#ifndef OPENMM_CUSTOMCOMPOUNDBONDCPUKERNELFACTORY_H_
#define OPENMM_CUSTOMCOMPOUNDBONDCPUKERNELFACTORY_H_

/* -------------------------------------------------------------------------- *
 *                              OpenMMCustomCompoundBond                              *
 * -------------------------------------------------------------------------- */

#include "openmm/KernelFactory.h"

namespace OpenMM {

class CustomCompoundBondCpuKernelFactory : public KernelFactory {
public:
    KernelImpl* createKernelImpl(std::string name, const Platform& platform, ContextImpl& context) const;
};

} // namespace OpenMM

#endif /*OPENMM_CUSTOMCOMPOUNDBONDCPUKERNELFACTORY_H_*/
