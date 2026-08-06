from distutils.core import setup
from distutils.extension import Extension
import os
import platform

openmm_dir = '@OPENMM_DIR@'
customcompoundbondplugin_header_dir = '@CUSTOMCOMPOUNDBONDPLUGIN_HEADER_DIR@'
customcompoundbondplugin_library_dir = '@CUSTOMCOMPOUNDBONDPLUGIN_LIBRARY_DIR@'

extra_compile_args = ['-std=c++11']
extra_link_args = []

if platform.system() == 'Darwin':
    extra_compile_args += ['-stdlib=libc++', '-mmacosx-version-min=10.7']
    extra_link_args += [
        '-stdlib=libc++',
        '-mmacosx-version-min=10.7',
        '-Wl,-rpath,' + os.path.join(openmm_dir, 'lib'),
        '-Wl,-rpath,' + customcompoundbondplugin_library_dir,
    ]

extension = Extension(
    name='_customcompoundbondplugin',
    sources=['CustomCompoundBondPluginWrapper.cpp'],
    libraries=['OpenMM', 'OpenMMCustomCompoundBond'],
    include_dirs=[os.path.join(openmm_dir, 'include'), customcompoundbondplugin_header_dir],
    library_dirs=[os.path.join(openmm_dir, 'lib'), customcompoundbondplugin_library_dir],
    extra_compile_args=extra_compile_args,
    extra_link_args=extra_link_args,
)

setup(
    name='customcompoundbondplugin',
    version='1.0',
    py_modules=['customcompoundbondplugin'],
    ext_modules=[extension],
)
