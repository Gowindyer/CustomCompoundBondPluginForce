/* -------------------------------------------------------------------------- *
 *                                   OpenMM                                   *
 * -------------------------------------------------------------------------- *
 * This is part of the OpenMM molecular simulation toolkit.                   *
 * See https://openmm.org/development.                                        *
 *                                                                            *
 * Portions copyright (c) 2008-2016 Stanford University and the Authors.      *
 * Authors: Peter Eastman                                                     *
 * Contributors:                                                              *
 *                                                                            *
 * Permission is hereby granted, free of charge, to any person obtaining a    *
 * copy of this software and associated documentation files (the "Software"), *
 * to deal in the Software without restriction, including without limitation  *
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,   *
 * and/or sell copies of the Software, and to permit persons to whom the      *
 * Software is furnished to do so, subject to the following conditions:       *
 *                                                                            *
 * The above copyright notice and this permission notice shall be included in *
 * all copies or substantial portions of the Software.                        *
 *                                                                            *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR *
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,   *
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL    *
 * THE AUTHORS, CONTRIBUTORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,    *
 * DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR      *
 * OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE  *
 * USE OR OTHER DEALINGS IN THE SOFTWARE.                                     *
 * -------------------------------------------------------------------------- */

#include "openmm/Force.h"
#include "openmm/OpenMMException.h"
#include "openmm/CustomCompoundBondPluginForce.h"
#include "openmm/internal/AssertionUtilities.h"
#include "openmm/internal/CustomCompoundBondPluginForceImpl.h"
#include <cmath>
#include <map>
#include <set>
#include <sstream>
#include <utility>

using namespace OpenMM;
using std::map;
using std::pair;
using std::set;
using std::string;
using std::stringstream;
using std::vector;

CustomCompoundBondPluginForce::CustomCompoundBondPluginForce(int numParticles, const string& energy) :
        particlesPerBond(numParticles), energyExpression(energy), usePeriodic(false), useCutoff(false), cutoffDistance(1.0), cutoffParticle1(0), cutoffParticle2(numParticles > 1 ? 1 : 0) {
}


CustomCompoundBondPluginForce::~CustomCompoundBondPluginForce() {
    for (auto function : functions)
        delete function.function;
}

const string& CustomCompoundBondPluginForce::getEnergyFunction() const {
    return energyExpression;
}

void CustomCompoundBondPluginForce::setEnergyFunction(const std::string& energy) {
    energyExpression = energy;
}

int CustomCompoundBondPluginForce::addPerBondParameter(const string& name) {
    bondParameters.push_back(BondParameterInfo(name));
    return bondParameters.size()-1;
}

const string& CustomCompoundBondPluginForce::getPerBondParameterName(int index) const {
    ASSERT_VALID_INDEX(index, bondParameters);
    return bondParameters[index].name;
}

void CustomCompoundBondPluginForce::setPerBondParameterName(int index, const string& name) {
    ASSERT_VALID_INDEX(index, bondParameters);
    bondParameters[index].name = name;
}

int CustomCompoundBondPluginForce::addGlobalParameter(const string& name, double defaultValue) {
    globalParameters.push_back(GlobalParameterInfo(name, defaultValue));
    return globalParameters.size()-1;
}

const string& CustomCompoundBondPluginForce::getGlobalParameterName(int index) const {
    ASSERT_VALID_INDEX(index, globalParameters);
    return globalParameters[index].name;
}

void CustomCompoundBondPluginForce::setGlobalParameterName(int index, const string& name) {
    ASSERT_VALID_INDEX(index, globalParameters);
    globalParameters[index].name = name;
}

double CustomCompoundBondPluginForce::getGlobalParameterDefaultValue(int index) const {
    ASSERT_VALID_INDEX(index, globalParameters);
    return globalParameters[index].defaultValue;
}

void CustomCompoundBondPluginForce::setGlobalParameterDefaultValue(int index, double defaultValue) {
    ASSERT_VALID_INDEX(index, globalParameters);
    globalParameters[index].defaultValue = defaultValue;
}

void CustomCompoundBondPluginForce::addEnergyParameterDerivative(const string& name) {
    for (int i = 0; i < globalParameters.size(); i++)
        if (name == globalParameters[i].name) {
            energyParameterDerivatives.push_back(i);
            return;
        }
    throw OpenMMException(string("addEnergyParameterDerivative: Unknown global parameter '"+name+"'"));
}

const string& CustomCompoundBondPluginForce::getEnergyParameterDerivativeName(int index) const {
    ASSERT_VALID_INDEX(index, energyParameterDerivatives);
    return globalParameters[energyParameterDerivatives[index]].name;
}

int CustomCompoundBondPluginForce::addBond(const vector<int>& particles, const vector<double>& parameters) {
    if (particles.size() != particlesPerBond)
        throw OpenMMException("CustomCompoundBondPluginForce: wrong number of particles specified for a bond.");
    bonds.push_back(BondInfo(particles, parameters));
    return bonds.size()-1;
}

void CustomCompoundBondPluginForce::getBondParameters(int index, vector<int>& particles, std::vector<double>& parameters) const {
    ASSERT_VALID_INDEX(index, bonds);
    particles = bonds[index].particles;
    parameters = bonds[index].parameters;
}

void CustomCompoundBondPluginForce::setBondParameters(int index, const vector<int>& particles, const vector<double>& parameters) {
    ASSERT_VALID_INDEX(index, bonds);
    if (particles.size() != particlesPerBond)
        throw OpenMMException("CustomCompoundBondPluginForce: wrong number of particles specified for a bond.");
    bonds[index].particles = particles;
    bonds[index].parameters = parameters;
}

int CustomCompoundBondPluginForce::addTabulatedFunction(const std::string& name, TabulatedFunction* function) {
    functions.push_back(FunctionInfo(name, function));
    return functions.size()-1;
}

const TabulatedFunction& CustomCompoundBondPluginForce::getTabulatedFunction(int index) const {
    ASSERT_VALID_INDEX(index, functions);
    return *functions[index].function;
}

TabulatedFunction& CustomCompoundBondPluginForce::getTabulatedFunction(int index) {
    ASSERT_VALID_INDEX(index, functions);
    return *functions[index].function;
}

const string& CustomCompoundBondPluginForce::getTabulatedFunctionName(int index) const {
    ASSERT_VALID_INDEX(index, functions);
    return functions[index].name;
}

int CustomCompoundBondPluginForce::addFunction(const std::string& name, const std::vector<double>& values, double min, double max) {
    functions.push_back(FunctionInfo(name, new Continuous1DFunction(values, min, max)));
    return functions.size()-1;
}

void CustomCompoundBondPluginForce::getFunctionParameters(int index, std::string& name, std::vector<double>& values, double& min, double& max) const {
    ASSERT_VALID_INDEX(index, functions);
    Continuous1DFunction* function = dynamic_cast<Continuous1DFunction*>(functions[index].function);
    if (function == NULL)
        throw OpenMMException("CustomCompoundBondPluginForce: function is not a Continuous1DFunction");
    name = functions[index].name;
    function->getFunctionParameters(values, min, max);
}

void CustomCompoundBondPluginForce::setFunctionParameters(int index, const std::string& name, const std::vector<double>& values, double min, double max) {
    ASSERT_VALID_INDEX(index, functions);
    Continuous1DFunction* function = dynamic_cast<Continuous1DFunction*>(functions[index].function);
    if (function == NULL)
        throw OpenMMException("CustomCompoundBondPluginForce: function is not a Continuous1DFunction");
    functions[index].name = name;
    function->setFunctionParameters(values, min, max);
}

ForceImpl* CustomCompoundBondPluginForce::createImpl() const {
    return new CustomCompoundBondPluginForceImpl(*this);
}

void CustomCompoundBondPluginForce::updateParametersInContext(Context& context) {
    dynamic_cast<CustomCompoundBondPluginForceImpl&>(getImplInContext(context)).updateParametersInContext(getContextImpl(context));
}

void CustomCompoundBondPluginForce::setUsesCutoff(bool cutoff) {
    if (cutoff && particlesPerBond < 2)
        throw OpenMMException("CustomCompoundBondPluginForce: a cutoff requires at least two particles per bond.");
    useCutoff = cutoff;
}

bool CustomCompoundBondPluginForce::usesCutoff() const {
    return useCutoff;
}

void CustomCompoundBondPluginForce::setCutoffDistance(double distance) {
    if (distance < 0.0)
        throw OpenMMException("CustomCompoundBondPluginForce: cutoff distance cannot be negative.");
    cutoffDistance = distance;
}

double CustomCompoundBondPluginForce::getCutoffDistance() const {
    return cutoffDistance;
}

void CustomCompoundBondPluginForce::setCutoffReferenceParticles(int particle1, int particle2) {
    if (particle1 < 1 || particle1 > particlesPerBond || particle2 < 1 || particle2 > particlesPerBond)
        throw OpenMMException("CustomCompoundBondPluginForce: cutoff reference particles must be between 1 and the number of particles per bond.");
    if (particle1 == particle2)
        throw OpenMMException("CustomCompoundBondPluginForce: cutoff reference particles must be different.");
    cutoffParticle1 = particle1-1;
    cutoffParticle2 = particle2-1;
}

void CustomCompoundBondPluginForce::getCutoffReferenceParticles(int& particle1, int& particle2) const {
    particle1 = cutoffParticle1+1;
    particle2 = cutoffParticle2+1;
}

void CustomCompoundBondPluginForce::setUsesPeriodicBoundaryConditions(bool periodic) {
    usePeriodic = periodic;
}

bool CustomCompoundBondPluginForce::usesPeriodicBoundaryConditions() const {
    return usePeriodic;
}

int CustomCompoundBondPluginForce::getNumParticlesPerBond() const {
    return particlesPerBond;
}

int CustomCompoundBondPluginForce::getNumBonds() const {
    return bonds.size();
}

int CustomCompoundBondPluginForce::getNumPerBondParameters() const {
    return bondParameters.size();
}

int CustomCompoundBondPluginForce::getNumGlobalParameters() const {
    return globalParameters.size();
}

int CustomCompoundBondPluginForce::getNumEnergyParameterDerivatives() const {
    return energyParameterDerivatives.size();
}

int CustomCompoundBondPluginForce::getNumTabulatedFunctions() const {
    return functions.size();
}

int CustomCompoundBondPluginForce::getNumFunctions() const {
    return functions.size();
}
