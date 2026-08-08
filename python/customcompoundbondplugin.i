%module customcompoundbondplugin

%pythonbegin %{
import sys
_openmm_was_imported = "openmm" in sys.modules or "openmm.openmm" in sys.modules
%}

%import(module="openmm.openmm") "swig/OpenMMSwigHeaders.i"
%include "swig/typemaps.i"
%include <std_string.i>
%include <std_vector.i>

%template(DoubleVector) std::vector<double>;
%template(IntVector) std::vector<int>;

%{
#include "openmm/CustomCompoundBondPluginForce.h"
#include "OpenMM.h"
#include "OpenMMAmoeba.h"
#include "OpenMMDrude.h"
#include "openmm/RPMDIntegrator.h"
#include "openmm/RPMDMonteCarloBarostat.h"
%}

%exception {
    try {
        $action
    } catch (std::exception &e) {
        PyErr_SetString(PyExc_Exception, const_cast<char*>(e.what()));
        return NULL;
    }
}

namespace OpenMM {

class CustomCompoundBondPluginForce : public Force {
public:
    explicit CustomCompoundBondPluginForce(int numParticles, const std::string& energy);
    int getNumParticlesPerBond() const;
    int getNumBonds() const;
    int getNumPerBondParameters() const;
    int getNumGlobalParameters() const;
    int getNumEnergyParameterDerivatives() const;
    int getNumTabulatedFunctions() const;
    int getNumFunctions() const;
    const std::string& getEnergyFunction() const;
    void setEnergyFunction(const std::string& energy);
    int addPerBondParameter(const std::string& name);
    const std::string& getPerBondParameterName(int index) const;
    void setPerBondParameterName(int index, const std::string& name);
    int addGlobalParameter(const std::string& name, double defaultValue);
    const std::string& getGlobalParameterName(int index) const;
    void setGlobalParameterName(int index, const std::string& name);
    double getGlobalParameterDefaultValue(int index) const;
    void setGlobalParameterDefaultValue(int index, double defaultValue);
    void addEnergyParameterDerivative(const std::string& name);
    const std::string& getEnergyParameterDerivativeName(int index) const;
    int addBond(const std::vector<int>& particles, const std::vector<double>& parameters=std::vector<double>());

    %apply std::vector< int > & OUTPUT { std::vector< int > & particles };
    %apply std::vector< double > & OUTPUT { std::vector< double > & parameters };
    void getBondParameters(int index, std::vector<int>& particles, std::vector<double>& parameters) const;
    %clear std::vector< int > & particles;
    %clear std::vector< double > & parameters;

    void setBondParameters(int index, const std::vector<int>& particles, const std::vector<double>& parameters=std::vector<double>());
    int addFunction(const std::string& name, const std::vector<double>& values, double min, double max);
    void updateParametersInContext(Context& context);
    void setUsesCutoff(bool cutoff);
    bool usesCutoff() const;
    void setCutoffDistance(double distance);
    double getCutoffDistance() const;
    void setCutoffReferenceParticles(int particle1, int particle2);

    %apply int & OUTPUT { int & particle1 };
    %apply int & OUTPUT { int & particle2 };
    void getCutoffReferenceParticles(int& particle1, int& particle2) const;
    %clear int & particle1;
    %clear int & particle2;

    void setUsesPeriodicBoundaryConditions(bool periodic);
    bool usesPeriodicBoundaryConditions() const;

    %extend {
        void updateParametersInContextFromAddress(unsigned long long contextAddress) {
            OpenMM::Context* context = reinterpret_cast<OpenMM::Context*>((uintptr_t) contextAddress);
            $self->updateParametersInContext(*context);
        }

        static OpenMM::CustomCompoundBondPluginForce& cast(OpenMM::Force& force) {
            return dynamic_cast<OpenMM::CustomCompoundBondPluginForce&>(force);
        }

        static bool isinstance(OpenMM::Force& force) {
            return (dynamic_cast<OpenMM::CustomCompoundBondPluginForce*>(&force) != NULL);
        }
    }
};

}

%pythoncode %{
import openmm

if _openmm_was_imported:
    DoubleVector = openmm.openmm.vectord
    IntVector = openmm.openmm.vectori

def _updateParametersInContext(self, context):
    return self.updateParametersInContextFromAddress(int(getattr(context, "this", context)))

CustomCompoundBondPluginForce.updateParametersInContext = _updateParametersInContext
%}
