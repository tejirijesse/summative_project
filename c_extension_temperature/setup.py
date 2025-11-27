from setuptools import setup, Extension

# Define the C extension module
temperature_module = Extension(
    'temperature',                    # Module name
    sources=['temperature.c'],        # Source files
    extra_compile_args=['-O3'],      # Optimization level 3
    include_dirs=[],                 # Additional include directories (if needed)
)

# Setup configuration
setup(
    name='temperature',
    version='1.0.0',
    description='C extension for efficient temperature data analysis',
    author='System Programming Project',
    ext_modules=[temperature_module],
    classifiers=[
        'Development Status :: 5 - Production/Stable',
        'Intended Audience :: Developers',
        'Programming Language :: Python :: 3',
        'Programming Language :: C',
    ],
    python_requires='>=3.6',
)
