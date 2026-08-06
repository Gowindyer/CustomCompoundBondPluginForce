#ifndef OPENMM_COMMONCUSTOMCOMPOUNDBONDPLUGINKERNELS_H_
#define OPENMM_COMMONCUSTOMCOMPOUNDBONDPLUGINKERNELS_H_

/* -------------------------------------------------------------------------- *
 *                              OpenMMCustomCompoundBond                              *
 * -------------------------------------------------------------------------- */

#include "openmm/CustomCompoundBondPluginKernels.h"
#include "openmm/common/ComputeArray.h"
#include "openmm/common/ComputeContext.h"
#include "openmm/common/ComputeParameterSet.h"
#include <map>
#include <string>
#include <vector>

namespace OpenMM {

class CommonCalcCustomCompoundBondPluginForceKernel : public CalcCustomCompoundBondPluginForceKernel {
public:
    CommonCalcCustomCompoundBondPluginForceKernel(std::string name, const Platform& platform, ComputeContext& cc, const System& system) :
            CalcCustomCompoundBondPluginForceKernel(name, platform), cc(cc), info(NULL), params(NULL), system(system) {
    }
    ~CommonCalcCustomCompoundBondPluginForceKernel();
    void initialize(const System& system, const CustomCompoundBondPluginForce& force);
    double execute(ContextImpl& context, bool includeForces, bool includeEnergy);
    void copyParametersToContext(ContextImpl& context, const CustomCompoundBondPluginForce& force);
private:
    class ForceInfo;
    class GlobalParamPreComputation;
    int numBonds;
    ComputeContext& cc;
    ForceInfo* info;
    ComputeParameterSet* params;
    std::vector<ComputeArray> tabulatedFunctionArrays;
    std::map<std::string, int> tabulatedFunctionUpdateCount;
    ComputeArray globalParamValuesArray;
    std::vector<std::string> globalParamNames;
    std::vector<double> globalParamValues;
    const System& system;
};

class CommonParallelCalcCustomCompoundBondPluginForceKernel : public CalcCustomCompoundBondPluginForceKernel {
public:
    CommonParallelCalcCustomCompoundBondPluginForceKernel(std::string name, const Platform& platform, ComputeContext& cc, const System& system);
    CommonCalcCustomCompoundBondPluginForceKernel& getKernel(int index) {
        return dynamic_cast<CommonCalcCustomCompoundBondPluginForceKernel&> (kernels[index].getImpl());
    }
    void initialize(const System& system, const CustomCompoundBondPluginForce& force);
    double execute(ContextImpl& context, bool includeForces, bool includeEnergy);
    void copyParametersToContext(ContextImpl& context, const CustomCompoundBondPluginForce& force);
private:
    class Task;
    ComputeContext& cc;
    std::vector<Kernel> kernels;
};

} // namespace OpenMM

#endif /*OPENMM_COMMONCUSTOMCOMPOUNDBONDPLUGINKERNELS_H_*/
