#ifndef OPENMM_CUSTOMCOMPOUNDBONDREFERENCEKERNELS_H_
#define OPENMM_CUSTOMCOMPOUNDBONDREFERENCEKERNELS_H_

/* -------------------------------------------------------------------------- *
 *                              OpenMMCustomCompoundBond                              *
 * -------------------------------------------------------------------------- */

#include "openmm/CustomCompoundBondPluginKernels.h"
#include <map>
#include <string>
#include <vector>

namespace OpenMM {

class ReferenceCustomCompoundBondIxn;

class CustomCompoundBondReferenceCalcCustomCompoundBondPluginForceKernel : public CalcCustomCompoundBondPluginForceKernel {
public:
    CustomCompoundBondReferenceCalcCustomCompoundBondPluginForceKernel(std::string name, const Platform& platform) :
            CalcCustomCompoundBondPluginForceKernel(name, platform), ixn(NULL) {
    }
    ~CustomCompoundBondReferenceCalcCustomCompoundBondPluginForceKernel();
    void initialize(const System& system, const CustomCompoundBondPluginForce& force);
    double execute(ContextImpl& context, bool includeForces, bool includeEnergy);
    void copyParametersToContext(ContextImpl& context, const CustomCompoundBondPluginForce& force);
private:
    void createInteraction(const CustomCompoundBondPluginForce& force);
    int numBonds;
    ReferenceCustomCompoundBondIxn* ixn;
    std::vector<std::vector<int> > bondParticles;
    std::vector<std::vector<double> > bondParamArray;
    std::vector<std::string> globalParameterNames, energyParamDerivNames;
    std::map<std::string, int> tabulatedFunctionUpdateCount;
    bool usePeriodic;
    Vec3* boxVectors;
};

} // namespace OpenMM

#endif /*OPENMM_CUSTOMCOMPOUNDBONDREFERENCEKERNELS_H_*/
