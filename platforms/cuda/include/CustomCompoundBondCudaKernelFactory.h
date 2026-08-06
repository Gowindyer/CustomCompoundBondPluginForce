#ifndef OPENMM_CUSTOMCOMPOUNDBONDCUDAKERNELFACTORY_H_
#define OPENMM_CUSTOMCOMPOUNDBONDCUDAKERNELFACTORY_H_

/* -------------------------------------------------------------------------- *
 *                              OpenMMCustomCompoundBond                              *
 * -------------------------------------------------------------------------- */

#include "openmm/KernelFactory.h"

namespace OpenMM {

class CustomCompoundBondCudaKernelFactory : public KernelFactory {
public:
    KernelImpl* createKernelImpl(std::string name, const Platform& platform, ContextImpl& context) const;
};

} // namespace OpenMM

#endif /*OPENMM_CUSTOMCOMPOUNDBONDCUDAKERNELFACTORY_H_*/
