/* -------------------------------------------------------------------------- *
 *                              OpenMMCustomCompoundBond                      *
 * -------------------------------------------------------------------------- */

#include "CustomCompoundBondReferenceKernels.h"
#include "openmm/CustomCompoundBondPluginForce.h"
#include "openmm/OpenMMException.h"
#include "openmm/internal/ContextImpl.h"
#include "openmm/internal/CustomCompoundBondPluginForceImpl.h"
#include "openmm/reference/ReferenceCustomCompoundBondIxn.h"
#include "openmm/reference/ReferenceForce.h"
#include "openmm/reference/ReferencePlatform.h"
#include "openmm/reference/ReferencePointFunctions.h"
#include "openmm/reference/ReferenceTabulatedFunction.h"
#include <map>
#include <string>
#include <vector>

using namespace OpenMM;
using namespace std;

static vector<Vec3>& extractPositions(ContextImpl& context) {
    ReferencePlatform::PlatformData* data = reinterpret_cast<ReferencePlatform::PlatformData*>(context.getPlatformData());
    return *data->positions;
}

static vector<Vec3>& extractForces(ContextImpl& context) {
    ReferencePlatform::PlatformData* data = reinterpret_cast<ReferencePlatform::PlatformData*>(context.getPlatformData());
    return *data->forces;
}

static Vec3* extractBoxVectors(ContextImpl& context) {
    ReferencePlatform::PlatformData* data = reinterpret_cast<ReferencePlatform::PlatformData*>(context.getPlatformData());
    return data->periodicBoxVectors;
}

static map<string, double>& extractEnergyParameterDerivatives(ContextImpl& context) {
    ReferencePlatform::PlatformData* data = reinterpret_cast<ReferencePlatform::PlatformData*>(context.getPlatformData());
    return *data->energyParameterDerivatives;
}

namespace OpenMM {

CustomCompoundBondReferenceCalcCustomCompoundBondPluginForceKernel::~CustomCompoundBondReferenceCalcCustomCompoundBondPluginForceKernel() {
    if (ixn != NULL)
        delete ixn;
}

void CustomCompoundBondReferenceCalcCustomCompoundBondPluginForceKernel::initialize(const System& system, const CustomCompoundBondPluginForce& force) {
    usePeriodic = force.usesPeriodicBoundaryConditions();
    useCutoff = force.usesCutoff();
    cutoffDistance2 = force.getCutoffDistance()*force.getCutoffDistance();
    force.getCutoffReferenceParticles(cutoffParticle1, cutoffParticle2);
    cutoffParticle1--;
    cutoffParticle2--;

    numBonds = force.getNumBonds();
    particlesPerBond = force.getNumParticlesPerBond();
    bondParticles.resize(numBonds);
    bondParamArray.resize(numBonds);
    for (int i = 0; i < numBonds; ++i)
        force.getBondParameters(i, bondParticles[i], bondParamArray[i]);

    for (int i = 0; i < force.getNumTabulatedFunctions(); i++)
        tabulatedFunctionUpdateCount[force.getTabulatedFunctionName(i)] = force.getTabulatedFunction(i).getUpdateCount();

    createInteraction(force);
}

void CustomCompoundBondReferenceCalcCustomCompoundBondPluginForceKernel::createInteraction(const CustomCompoundBondPluginForce& force) {
    bondParameterNames.clear();
    globalParameterNames.clear();
    energyParamDerivNames.clear();
    energyParamDerivExpressions.clear();

    map<string, Lepton::CustomFunction*> functions;
    for (int i = 0; i < force.getNumTabulatedFunctions(); i++)
        functions[force.getTabulatedFunctionName(i)] = createReferenceTabulatedFunction(force.getTabulatedFunction(i));

    functions["pointdistance"] = new ReferencePointDistanceFunction(usePeriodic, &boxVectors);
    functions["pointangle"] = new ReferencePointAngleFunction(usePeriodic, &boxVectors);
    functions["pointdihedral"] = new ReferencePointDihedralFunction(usePeriodic, &boxVectors);

    energyExpression = CustomCompoundBondPluginForceImpl::prepareExpression(force, functions);
    for (int i = 0; i < force.getNumPerBondParameters(); i++)
        bondParameterNames.push_back(force.getPerBondParameterName(i));
    for (int i = 0; i < force.getNumGlobalParameters(); i++)
        globalParameterNames.push_back(force.getGlobalParameterName(i));
    for (int i = 0; i < force.getNumEnergyParameterDerivatives(); i++) {
        string param = force.getEnergyParameterDerivativeName(i);
        energyParamDerivNames.push_back(param);
        energyParamDerivExpressions.push_back(energyExpression.differentiate(param).createCompiledExpression());
    }
    ixn = new ReferenceCustomCompoundBondIxn(particlesPerBond, bondParticles, energyExpression, bondParameterNames, energyParamDerivExpressions);

    for (auto& function : functions)
        delete function.second;
}

double CustomCompoundBondReferenceCalcCustomCompoundBondPluginForceKernel::execute(ContextImpl& context, bool includeForces, bool includeEnergy) {
    vector<Vec3>& posData = extractPositions(context);
    vector<Vec3>& forceData = extractForces(context);
    double energy = 0;
    map<string, double> globalParameters;
    for (auto& name : globalParameterNames)
        globalParameters[name] = context.getParameter(name);
    if (usePeriodic) {
        boxVectors = extractBoxVectors(context);
        ixn->setPeriodic(boxVectors);
    }
    vector<double> energyParamDerivValues(energyParamDerivNames.size()+1, 0.0);
    if (useCutoff) {
        vector<vector<int> > activeBondParticles;
        vector<vector<double> > activeBondParamArray;
        for (int i = 0; i < numBonds; i++) {
            if (isBondInsideCutoff(posData, bondParticles[i])) {
                activeBondParticles.push_back(bondParticles[i]);
                activeBondParamArray.push_back(bondParamArray[i]);
            }
        }
        if (activeBondParticles.size() > 0) {
            ReferenceCustomCompoundBondIxn activeIxn(particlesPerBond, activeBondParticles, energyExpression, bondParameterNames, energyParamDerivExpressions);
            if (usePeriodic)
                activeIxn.setPeriodic(boxVectors);
            activeIxn.calculatePairIxn(posData, activeBondParamArray, globalParameters, forceData, includeEnergy ? &energy : NULL, &energyParamDerivValues[0]);
        }
    }
    else
        ixn->calculatePairIxn(posData, bondParamArray, globalParameters, forceData, includeEnergy ? &energy : NULL, &energyParamDerivValues[0]);
    map<string, double>& energyParamDerivs = extractEnergyParameterDerivatives(context);
    for (int i = 0; i < energyParamDerivNames.size(); i++)
        energyParamDerivs[energyParamDerivNames[i]] += energyParamDerivValues[i];
    return energy;
}

bool CustomCompoundBondReferenceCalcCustomCompoundBondPluginForceKernel::isBondInsideCutoff(const vector<Vec3>& posData, const vector<int>& particles) const {
    double deltaR[ReferenceForce::LastDeltaRIndex];
    int particle1 = particles[cutoffParticle1];
    int particle2 = particles[cutoffParticle2];
    if (usePeriodic)
        ReferenceForce::getDeltaRPeriodic(posData[particle1], posData[particle2], boxVectors, deltaR);
    else
        ReferenceForce::getDeltaR(posData[particle1], posData[particle2], deltaR);
    return (deltaR[ReferenceForce::R2Index] <= cutoffDistance2);
}

void CustomCompoundBondReferenceCalcCustomCompoundBondPluginForceKernel::copyParametersToContext(ContextImpl& context, const CustomCompoundBondPluginForce& force) {
    if (numBonds != force.getNumBonds())
        throw OpenMMException("updateParametersInContext: The number of bonds has changed");

    int numParameters = force.getNumPerBondParameters();
    const vector<vector<int> >& bondAtoms = ixn->getBondAtoms();
    vector<int> particles;
    vector<double> params;
    for (int i = 0; i < numBonds; ++i) {
        force.getBondParameters(i, particles, params);
        for (int j = 0; j < particles.size(); j++)
            if (particles[j] != bondAtoms[i][j])
                throw OpenMMException("updateParametersInContext: The set of particles in a bond has changed");
        for (int j = 0; j < numParameters; j++)
            bondParamArray[i][j] = params[j];
    }

    bool changed = false;
    for (int i = 0; i < force.getNumTabulatedFunctions(); i++) {
        string name = force.getTabulatedFunctionName(i);
        if (force.getTabulatedFunction(i).getUpdateCount() != tabulatedFunctionUpdateCount[name]) {
            tabulatedFunctionUpdateCount[name] = force.getTabulatedFunction(i).getUpdateCount();
            changed = true;
        }
    }
    if (changed) {
        delete ixn;
        ixn = NULL;
        createInteraction(force);
    }
}

} // namespace OpenMM
