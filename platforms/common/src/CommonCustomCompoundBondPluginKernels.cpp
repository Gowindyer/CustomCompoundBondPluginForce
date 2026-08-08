/* -------------------------------------------------------------------------- *
 *                              OpenMMCustomCompoundBond                      *
 * -------------------------------------------------------------------------- */

#ifdef WIN32
  #define _USE_MATH_DEFINES
#endif

#include "CommonCustomCompoundBondPluginKernels.h"
#include "CommonCustomCompoundBondPluginKernelSources.h"
#include "openmm/CustomCompoundBondPluginForce.h"
#include "openmm/OpenMMException.h"
#include "openmm/common/CommonKernelUtilities.h"
#include "openmm/common/ComputeForceInfo.h"
#include "openmm/common/ComputeParameterInfo.h"
#include "openmm/common/ContextSelector.h"
#include "openmm/common/ExpressionUtilities.h"
#include "openmm/internal/CustomCompoundBondPluginForceImpl.h"
#include "lepton/ParsedExpression.h"
#include <cmath>
#include <map>
#include <sstream>
#include <utility>

using namespace OpenMM;
using namespace std;

static ContextImpl& getContextImplReference(ContextImpl& context) {
    return context;
}

static ContextImpl& getContextImplReference(ContextImpl* context) {
    return *context;
}

class CommonCalcCustomCompoundBondPluginForceKernel::ForceInfo : public ComputeForceInfo {
public:
    ForceInfo(const CustomCompoundBondPluginForce& force) : force(force) {
    }
    int getNumParticleGroups() {
        return force.getNumBonds();
    }
    void getParticlesInGroup(int index, vector<int>& particles) {
        thread_local static vector<double> parameters;
        force.getBondParameters(index, particles, parameters);
    }
    bool areGroupsIdentical(int group1, int group2) {
        thread_local static vector<int> particles;
        thread_local static vector<double> parameters1, parameters2;
        force.getBondParameters(group1, particles, parameters1);
        force.getBondParameters(group2, particles, parameters2);
        for (int i = 0; i < (int) parameters1.size(); i++)
            if (parameters1[i] != parameters2[i])
                return false;
        return true;
    }
private:
    const CustomCompoundBondPluginForce& force;
};

class CommonCalcCustomCompoundBondPluginForceKernel::GlobalParamPreComputation : public ComputeContext::ForcePreComputation {
public:
    GlobalParamPreComputation(ComputeContext& cc, vector<string>& paramNames, vector<double>& paramValues, ComputeArray& paramValuesArray, int forceGroup) :
            cc(cc), paramNames(paramNames), paramValues(paramValues), paramValuesArray(paramValuesArray), forceGroup(forceGroup) {
    }
    void computeForceAndEnergy(bool includeForces, bool includeEnergy, int groups) {
        if ((groups&(1<<forceGroup)) == 0)
            return;
        bool changed = false;
        for (int i = 0; i < (int) paramNames.size(); i++) {
            double value = getContextImplReference(cc.getContextImpl()).getParameter(paramNames[i]);
            if (value != paramValues[i]) {
                paramValues[i] = value;
                changed = true;
            }
        }
        if (changed)
            paramValuesArray.upload(paramValues, true);
    }
private:
    ComputeContext& cc;
    vector<string>& paramNames;
    vector<double>& paramValues;
    ComputeArray& paramValuesArray;
    int forceGroup;
};

CommonCalcCustomCompoundBondPluginForceKernel::~CommonCalcCustomCompoundBondPluginForceKernel() {
    ContextSelector selector(cc);
    if (params != NULL)
        delete params;
}

void CommonCalcCustomCompoundBondPluginForceKernel::initialize(const System& system, const CustomCompoundBondPluginForce& force) {
    ContextSelector selector(cc);
    int numContexts = cc.getNumContexts();
    int startIndex = cc.getContextIndex()*force.getNumBonds()/numContexts;
    int endIndex = (cc.getContextIndex()+1)*force.getNumBonds()/numContexts;
    numBonds = endIndex-startIndex;
    if (numBonds == 0)
        return;
    int particlesPerBond = force.getNumParticlesPerBond();
    vector<vector<int> > atoms(numBonds, vector<int>(particlesPerBond));
    params = new ComputeParameterSet(cc, force.getNumPerBondParameters(), numBonds, "customCompoundBondPluginParams", false, cc.getUseDoublePrecision());
    vector<vector<double> > paramVector(numBonds);
    for (int i = 0; i < numBonds; i++)
        force.getBondParameters(startIndex+i, atoms[i], paramVector[i]);
    params->setParameterValues(paramVector, true);
    info = new ForceInfo(force);
    cc.addForce(info);

    map<string, Lepton::CustomFunction*> functions;
    vector<pair<string, string> > functionDefinitions;
    vector<const TabulatedFunction*> functionList;
    tabulatedFunctionArrays.resize(force.getNumTabulatedFunctions());
    for (int i = 0; i < force.getNumTabulatedFunctions(); i++) {
        functionList.push_back(&force.getTabulatedFunction(i));
        string name = force.getTabulatedFunctionName(i);
        tabulatedFunctionUpdateCount[name] = force.getTabulatedFunction(i).getUpdateCount();
        functions[name] = cc.getExpressionUtilities().getFunctionPlaceholder(force.getTabulatedFunction(i));
        int width;
        vector<float> f = cc.getExpressionUtilities().computeFunctionCoefficients(force.getTabulatedFunction(i), width);
        tabulatedFunctionArrays[i].initialize<float>(cc, f.size(), "TabulatedFunction");
        tabulatedFunctionArrays[i].upload(f);
        string arrayName = cc.getBondedUtilities().addArgument(tabulatedFunctionArrays[i], width == 1 ? "float" : "float"+cc.intToString(width));
        functionDefinitions.push_back(make_pair(name, arrayName));
    }

    map<string, string> variables;
    for (int i = 0; i < particlesPerBond; i++) {
        string index = cc.intToString(i+1);
        variables["x"+index] = "pos"+index+".x";
        variables["y"+index] = "pos"+index+".y";
        variables["z"+index] = "pos"+index+".z";
    }
    for (int i = 0; i < force.getNumPerBondParameters(); i++) {
        const string& name = force.getPerBondParameterName(i);
        variables[name] = "bondParams"+params->getParameterSuffix(i);
    }
    if (force.getNumGlobalParameters() > 0) {
        int elementSize = (cc.getUseDoublePrecision() ? sizeof(double) : sizeof(float));
        globalParamValuesArray.initialize(cc, force.getNumGlobalParameters(), elementSize, "customCompoundBondPluginGlobalParams");
        globalParamNames.resize(force.getNumGlobalParameters());
        globalParamValues.resize(force.getNumGlobalParameters());
        for (int i = 0; i < force.getNumGlobalParameters(); i++) {
            globalParamNames[i] = force.getGlobalParameterName(i);
            globalParamValues[i] = force.getGlobalParameterDefaultValue(i);
        }
        globalParamValuesArray.upload(globalParamValues, true);
        cc.addPreComputation(new GlobalParamPreComputation(cc, globalParamNames, globalParamValues, globalParamValuesArray, force.getForceGroup()));
        string argName = cc.getBondedUtilities().addArgument(globalParamValuesArray, "real");
        for (int i = 0; i < force.getNumGlobalParameters(); i++) {
            const string& name = force.getGlobalParameterName(i);
            string value = argName+"["+cc.intToString(i)+"]";
            variables[name] = value;
        }
    }

    Lepton::ParsedExpression energyExpression = CustomCompoundBondPluginForceImpl::prepareExpression(force, functions);
    map<string, Lepton::ParsedExpression> forceExpressions;
    stringstream compute;
    for (int i = 0; i < (int) params->getParameterInfos().size(); i++) {
        ComputeParameterInfo& parameter = params->getParameterInfos()[i];
        string argName = cc.getBondedUtilities().addArgument(parameter.getArray(), parameter.getType());
        compute << parameter.getType() << " bondParams" << (i+1) << " = " << argName << "[index];\n";
    }
    forceExpressions["energy += "] = energyExpression;
    for (int i = 0; i < force.getNumEnergyParameterDerivatives(); i++) {
        string paramName = force.getEnergyParameterDerivativeName(i);
        string derivVariable = cc.getBondedUtilities().addEnergyParameterDerivative(paramName);
        Lepton::ParsedExpression derivExpression = energyExpression.differentiate(paramName).optimize();
        forceExpressions[derivVariable+" += "] = derivExpression;
    }
    for (int i = 0; i < particlesPerBond; i++) {
        string istr = cc.intToString(i+1);
        string forceName = "force"+istr;
        compute << "real3 " << forceName << " = make_real3(0);\n";
        Lepton::ParsedExpression forceExpressionX = energyExpression.differentiate("x"+istr).optimize();
        Lepton::ParsedExpression forceExpressionY = energyExpression.differentiate("y"+istr).optimize();
        Lepton::ParsedExpression forceExpressionZ = energyExpression.differentiate("z"+istr).optimize();
        if (!isZeroExpression(forceExpressionX))
            forceExpressions[forceName+".x -= "] = forceExpressionX;
        if (!isZeroExpression(forceExpressionY))
            forceExpressions[forceName+".y -= "] = forceExpressionY;
        if (!isZeroExpression(forceExpressionZ))
            forceExpressions[forceName+".z -= "] = forceExpressionZ;
    }
    string expressionSource = cc.getExpressionUtilities().createExpressions(forceExpressions, variables, functionList, functionDefinitions, "temp", "real", force.usesPeriodicBoundaryConditions());
    if (force.usesCutoff()) {
        int cutoffParticle1, cutoffParticle2;
        force.getCutoffReferenceParticles(cutoffParticle1, cutoffParticle2);
        compute << "real3 cutoffDelta = make_real3(pos" << cutoffParticle2 << ".x-pos" << cutoffParticle1 << ".x, pos" << cutoffParticle2 << ".y-pos" << cutoffParticle1 << ".y, pos" << cutoffParticle2 << ".z-pos" << cutoffParticle1 << ".z);\n";
        if (force.usesPeriodicBoundaryConditions())
            compute << "APPLY_PERIODIC_TO_DELTA(cutoffDelta)\n";
        compute << "real cutoffR2 = cutoffDelta.x*cutoffDelta.x + cutoffDelta.y*cutoffDelta.y + cutoffDelta.z*cutoffDelta.z;\n";
        compute << "if (cutoffR2 <= " << cc.doubleToString(force.getCutoffDistance()*force.getCutoffDistance()) << ") {\n";
        compute << expressionSource;
        compute << "}\n";
    }
    else
        compute << expressionSource;
    cc.getBondedUtilities().addInteraction(atoms, compute.str(), force.getForceGroup());
    map<string, string> replacements;
    replacements["M_PI"] = cc.doubleToString(M_PI);
    cc.getBondedUtilities().addPrefixCode(cc.replaceStrings(CommonCustomCompoundBondPluginKernelSources::pointFunctions, replacements));
}

double CommonCalcCustomCompoundBondPluginForceKernel::execute(ContextImpl& context, bool includeForces, bool includeEnergy) {
    return 0.0;
}

void CommonCalcCustomCompoundBondPluginForceKernel::copyParametersToContext(ContextImpl& context, const CustomCompoundBondPluginForce& force) {
    ContextSelector selector(cc);
    int numContexts = cc.getNumContexts();
    int startIndex = cc.getContextIndex()*force.getNumBonds()/numContexts;
    int endIndex = (cc.getContextIndex()+1)*force.getNumBonds()/numContexts;
    if (numBonds != endIndex-startIndex)
        throw OpenMMException("updateParametersInContext: The number of bonds has changed");
    if (numBonds == 0)
        return;

    vector<vector<double> > paramVector(numBonds);
    vector<int> particles;
    for (int i = 0; i < numBonds; i++)
        force.getBondParameters(startIndex+i, particles, paramVector[i]);
    params->setParameterValues(paramVector, true);

    for (int i = 0; i < force.getNumTabulatedFunctions(); i++) {
        string name = force.getTabulatedFunctionName(i);
        if (force.getTabulatedFunction(i).getUpdateCount() != tabulatedFunctionUpdateCount[name]) {
            tabulatedFunctionUpdateCount[name] = force.getTabulatedFunction(i).getUpdateCount();
            int width;
            vector<float> f = cc.getExpressionUtilities().computeFunctionCoefficients(force.getTabulatedFunction(i), width);
            tabulatedFunctionArrays[i].upload(f);
        }
    }

    cc.invalidateMolecules(info, false, true);
}

class CommonParallelCalcCustomCompoundBondPluginForceKernel::Task : public ComputeContext::WorkTask {
public:
    Task(ContextImpl& context, CommonCalcCustomCompoundBondPluginForceKernel& kernel, bool includeForce,
            bool includeEnergy, double& energy) : context(context), kernel(kernel),
            includeForce(includeForce), includeEnergy(includeEnergy), energy(energy) {
    }
    void execute() {
        energy += kernel.execute(context, includeForce, includeEnergy);
    }
private:
    ContextImpl& context;
    CommonCalcCustomCompoundBondPluginForceKernel& kernel;
    bool includeForce, includeEnergy;
    double& energy;
};

CommonParallelCalcCustomCompoundBondPluginForceKernel::CommonParallelCalcCustomCompoundBondPluginForceKernel(std::string name, const Platform& platform, ComputeContext& cc, const System& system) :
        CalcCustomCompoundBondPluginForceKernel(name, platform), cc(cc) {
    for (ComputeContext* context : cc.getAllContexts())
        kernels.push_back(Kernel(new CommonCalcCustomCompoundBondPluginForceKernel(name, platform, *context, system)));
}

void CommonParallelCalcCustomCompoundBondPluginForceKernel::initialize(const System& system, const CustomCompoundBondPluginForce& force) {
    for (int i = 0; i < (int) kernels.size(); i++)
        getKernel(i).initialize(system, force);
}

double CommonParallelCalcCustomCompoundBondPluginForceKernel::execute(ContextImpl& context, bool includeForces, bool includeEnergy) {
    for (int i = 0; i < cc.getNumContexts(); i++) {
        ComputeContext::WorkThread& thread = cc.getAllContexts()[i]->getWorkThread();
        thread.addTask(new Task(context, getKernel(i), includeForces, includeEnergy, cc.getEnergyWorkspace()));
    }
    return 0.0;
}

void CommonParallelCalcCustomCompoundBondPluginForceKernel::copyParametersToContext(ContextImpl& context, const CustomCompoundBondPluginForce& force) {
    for (int i = 0; i < (int) kernels.size(); i++)
        getKernel(i).copyParametersToContext(context, force);
}
