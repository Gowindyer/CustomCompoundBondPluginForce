#ifndef OPENMM_CUSTOMCOMPOUNDBONDREFERENCEKERNELFACTORY_H_
#define OPENMM_CUSTOMCOMPOUNDBONDREFERENCEKERNELFACTORY_H_

/* -------------------------------------------------------------------------- *
 *                              OpenMMCustomCompoundBond                              *
 * -------------------------------------------------------------------------- */

#include "openmm/KernelFactory.h"

namespace OpenMM {

class CustomCompoundBondReferenceKernelFactory : public KernelFactory {
public:
    KernelImpl* createKernelImpl(std::string name, const Platform& platform, ContextImpl& context) const;
};

} // namespace OpenMM

#endif /*OPENMM_CUSTOMCOMPOUNDBONDREFERENCEKERNELFACTORY_H_*/
