import math
import os

import pytest

mm = pytest.importorskip("openmm")
plugin = pytest.importorskip("customcompoundbondplugin")
from openmm import unit

TOL = 1.0e-5


def _requested_cases():
    requested = os.environ.get("CUSTOMCOMPOUNDBOND_TEST_PLATFORMS")
    if requested:
        platforms = [name for name in requested.split(",") if name]
    else:
        platforms = ["Reference", "CPU"]

    cases = []
    for platform_name in platforms:
        if platform_name in ("CUDA", "OpenCL"):
            cases.append((platform_name, "single"))
            cases.append((platform_name, "mixed"))
            cases.append((platform_name, "double"))
        else:
            cases.append((platform_name, ""))
    return cases


cases = _requested_cases()
ids = [platform_name + precision for platform_name, precision in cases]


def _load_customcompoundbond_plugins():
    search_dirs = []
    for path in os.environ.get("CUSTOMCOMPOUNDBOND_PLUGIN_DIR", "").split(os.pathsep):
        if path:
            search_dirs.append(path)
    for path in os.environ.get("OPENMM_PLUGIN_DIR", "").split(os.pathsep):
        if path:
            search_dirs.append(path)

    seen = set()
    for path in search_dirs:
        path = os.path.abspath(path)
        if path in seen or not os.path.isdir(path):
            continue
        seen.add(path)
        mm.Platform.loadPluginsFromDirectory(path)


def _platform(platform_name, precision):
    _load_customcompoundbond_plugins()
    try:
        platform = mm.Platform.getPlatformByName(platform_name)
    except Exception as exc:
        pytest.skip(f"{platform_name} platform is not available: {exc}")
    properties = {}
    if precision:
        properties["Precision"] = precision
    return platform, properties


def _int_vector(values):
    vector = plugin.IntVector()
    for value in values:
        vector.append(int(value))
    return vector


def _double_vector(values):
    vector = plugin.DoubleVector()
    for value in values:
        vector.append(float(value))
    return vector


def _energy_value(energy):
    if unit.is_quantity(energy):
        return energy.value_in_unit(unit.kilojoule_per_mole)
    return energy


def _force_vec(force):
    if unit.is_quantity(force):
        return force.value_in_unit(unit.kilojoule_per_mole/unit.nanometer)
    return force


def _assert_equal_tol(expected, found, tol=TOL):
    expected_value = _energy_value(expected)
    found_value = _energy_value(found)
    scale = max(abs(expected_value), 1.0)
    assert abs(expected_value - found_value)/scale <= tol


def _assert_equal_vec(expected, found, tol=TOL):
    found = _force_vec(found)
    _assert_equal_tol(expected.x, found.x, tol)
    _assert_equal_tol(expected.y, found.y, tol)
    _assert_equal_tol(expected.z, found.z, tol)


def _create_context(system, platform_name, precision):
    platform, properties = _platform(platform_name, precision)
    integrator = mm.VerletIntegrator(0.01)
    try:
        return mm.Context(system, integrator, platform, properties)
    except mm.OpenMMException as exc:
        if platform_name in ("CUDA", "OpenCL") and "No compatible" in str(exc):
            label = f"{platform_name} {precision}" if precision else platform_name
            pytest.skip(f"{label} context is not available: {exc}")
        raise


@pytest.mark.parametrize("platform_name, precision", cases, ids=ids)
def test_system_add_force_and_compound_geometry(platform_name, precision):
    system = mm.System()
    for _ in range(3):
        system.addParticle(1.0)

    force = plugin.CustomCompoundBondPluginForce(3, "0.5*k*(distance(p1,p2)-r0)^2 + scale*x3")
    force.addPerBondParameter("k")
    force.addPerBondParameter("r0")
    force.addGlobalParameter("scale", 0.25)
    force.addBond(_int_vector([0, 1, 2]), _double_vector([2.0, 1.0]))
    system.addForce(force)

    assert force.getNumParticlesPerBond() == 3
    assert force.getNumBonds() == 1
    assert not force.usesPeriodicBoundaryConditions()
    assert not system.usesPeriodicBoundaryConditions()

    particles, parameters = force.getBondParameters(0)
    assert list(particles) == [0, 1, 2]
    assert list(parameters) == [2.0, 1.0]

    context = _create_context(system, platform_name, precision)
    context.setPositions([mm.Vec3(0, 0, 0), mm.Vec3(2, 0, 0), mm.Vec3(3, 0, 0)])
    state = context.getState(getForces=True, getEnergy=True)
    forces = state.getForces(asNumpy=False)

    _assert_equal_tol(1.75, state.getPotentialEnergy())
    _assert_equal_vec(mm.Vec3(2.0, 0, 0), forces[0])
    _assert_equal_vec(mm.Vec3(-2.0, 0, 0), forces[1])
    _assert_equal_vec(mm.Vec3(-0.25, 0, 0), forces[2])


@pytest.mark.parametrize("platform_name, precision", cases, ids=ids)
def test_update_parameters(platform_name, precision):
    system = mm.System()
    for _ in range(3):
        system.addParticle(1.0)

    force = plugin.CustomCompoundBondPluginForce(3, "0.5*k*(distance(p1,p2)-r0)^2 + scale*x3")
    force.addPerBondParameter("k")
    force.addPerBondParameter("r0")
    force.addGlobalParameter("scale", 0.25)
    particles = _int_vector([0, 1, 2])
    force.addBond(particles, _double_vector([2.0, 1.0]))
    system.addForce(force)

    context = _create_context(system, platform_name, precision)
    context.setPositions([mm.Vec3(0, 0, 0), mm.Vec3(2, 0, 0), mm.Vec3(3, 0, 0)])
    _assert_equal_tol(1.75, context.getState(getEnergy=True).getPotentialEnergy())

    force.setBondParameters(0, particles, _double_vector([4.0, 1.5]))
    force.updateParametersInContext(context)
    _assert_equal_tol(1.25, context.getState(getEnergy=True).getPotentialEnergy())


@pytest.mark.parametrize("platform_name, precision", cases, ids=ids)
def test_periodic_distance(platform_name, precision):
    system = mm.System()
    system.addParticle(1.0)
    system.addParticle(1.0)
    system.setDefaultPeriodicBoxVectors(mm.Vec3(3, 0, 0), mm.Vec3(0, 3, 0), mm.Vec3(0, 0, 3))

    force = plugin.CustomCompoundBondPluginForce(2, "0.5*k*(distance(p1,p2)-r0)^2")
    force.addPerBondParameter("k")
    force.addPerBondParameter("r0")
    force.addBond(_int_vector([0, 1]), _double_vector([2.0, 0.8]))
    force.setUsesPeriodicBoundaryConditions(True)
    system.addForce(force)

    context = _create_context(system, platform_name, precision)
    context.setPositions([mm.Vec3(0, 2, 0), mm.Vec3(0, 0, 0)])
    state = context.getState(getEnergy=True)

    _assert_equal_tol(0.04, state.getPotentialEnergy())


@pytest.mark.parametrize("platform_name, precision", cases, ids=ids)
def test_cutoff_reference_pair(platform_name, precision):
    system = mm.System()
    for _ in range(6):
        system.addParticle(1.0)

    force = plugin.CustomCompoundBondPluginForce(6, "scale*(distance(p2,p5)-r0)^2 + distance(p1,p6)")
    force.addPerBondParameter("r0")
    force.addGlobalParameter("scale", 2.0)
    force.addBond(_int_vector([0, 1, 2, 3, 4, 5]), _double_vector([0.2]))
    force.setUsesCutoff(True)
    force.setCutoffDistance(1.0)
    force.setCutoffReferenceParticles(2, 5)
    system.addForce(force)

    assert force.usesCutoff()
    assert force.getCutoffDistance() == 1.0
    assert list(force.getCutoffReferenceParticles()) == [2, 5]

    context = _create_context(system, platform_name, precision)
    positions = [
        mm.Vec3(0, 1, 0),
        mm.Vec3(0, 0, 0),
        mm.Vec3(0, 0, 1),
        mm.Vec3(0, 0, 2),
        mm.Vec3(2, 0, 0),
        mm.Vec3(0, 2, 0),
    ]
    context.setPositions(positions)
    state = context.getState(getForces=True, getEnergy=True)
    _assert_equal_tol(0.0, state.getPotentialEnergy())
    for force_vector in state.getForces(asNumpy=False):
        _assert_equal_vec(mm.Vec3(0, 0, 0), force_vector)

    positions[4] = mm.Vec3(0.5, 0, 0)
    context.setPositions(positions)
    _assert_equal_tol(1.18, context.getState(getEnergy=True).getPotentialEnergy())


@pytest.mark.parametrize("platform_name, precision", cases, ids=ids)
def test_periodic_cutoff_reference_pair(platform_name, precision):
    system = mm.System()
    for _ in range(6):
        system.addParticle(1.0)
    system.setDefaultPeriodicBoxVectors(mm.Vec3(3, 0, 0), mm.Vec3(0, 3, 0), mm.Vec3(0, 0, 3))

    force = plugin.CustomCompoundBondPluginForce(6, "scale*(distance(p2,p5)-r0)^2 + distance(p1,p6)")
    force.addPerBondParameter("r0")
    force.addGlobalParameter("scale", 2.0)
    force.addBond(_int_vector([0, 1, 2, 3, 4, 5]), _double_vector([0.2]))
    force.setUsesPeriodicBoundaryConditions(True)
    force.setUsesCutoff(True)
    force.setCutoffDistance(0.5)
    force.setCutoffReferenceParticles(2, 5)
    system.addForce(force)

    context = _create_context(system, platform_name, precision)
    context.setPositions([
        mm.Vec3(0, 1, 0),
        mm.Vec3(0, 2.8, 0),
        mm.Vec3(0, 0, 1),
        mm.Vec3(0, 0, 2),
        mm.Vec3(0, 0.1, 0),
        mm.Vec3(0, 2, 0),
    ])
    _assert_equal_tol(1.02, context.getState(getEnergy=True).getPotentialEnergy())


@pytest.mark.parametrize("platform_name, precision", cases, ids=ids)
def test_energy_parameter_derivatives(platform_name, precision):
    system = mm.System()
    for _ in range(4):
        system.addParticle(1.0)

    force = plugin.CustomCompoundBondPluginForce(4, "k*(dihedral(p1,p2,p3,p4)-theta0)^2")
    force.addGlobalParameter("theta0", 0.0)
    force.addGlobalParameter("k", 0.0)
    force.addEnergyParameterDerivative("theta0")
    force.addEnergyParameterDerivative("k")
    force.addBond(_int_vector([0, 1, 2, 3]), _double_vector([]))
    system.addForce(force)

    context = _create_context(system, platform_name, precision)
    context.setPositions([mm.Vec3(0, 2, 0), mm.Vec3(0, 0, 0), mm.Vec3(1, 0, 0), mm.Vec3(1, 1, 1)])

    theta = math.pi/4
    for i in range(10):
        theta0 = 0.1*i
        k = 10-i
        context.setParameter("theta0", theta0)
        context.setParameter("k", k)
        derivs = context.getState(getParameterDerivatives=True).getEnergyParameterDerivatives()
        _assert_equal_tol(-2*k*(theta-theta0), derivs["theta0"])
        _assert_equal_tol((theta-theta0)*(theta-theta0), derivs["k"])
