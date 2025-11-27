/*
 * C Extension for Python: Temperature Data Analysis
 * 
 * This module provides efficient statistical functions for analyzing
 * temperature sensor readings.
 * 
 * Functions:
 *   - min_temp(array): Returns minimum temperature
 *   - max_temp(array): Returns maximum temperature
 *   - avg_temp(array): Returns average temperature
 *   - variance_temp(array): Returns variance of temperatures
 *   - count_readings(array): Returns number of readings
 * 
 * Compilation: python3 setup.py build_ext --inplace
 * Usage: import temperature
 */

#define PY_SSIZE_T_CLEAN
#include <Python.h>
#include <math.h>

/*
 * Helper function to extract float array from Python list
 * Returns number of elements, or -1 on error
 * Allocates memory for array (caller must free)
 */
static int parse_float_array(PyObject *list, double **out_array) {
    if (!PyList_Check(list)) {
        PyErr_SetString(PyExc_TypeError, "Argument must be a list");
        return -1;
    }
    
    Py_ssize_t size = PyList_Size(list);
    if (size == 0) {
        PyErr_SetString(PyExc_ValueError, "List cannot be empty");
        return -1;
    }
    
    /* Allocate memory for array */
    double *array = (double *)malloc(size * sizeof(double));
    if (array == NULL) {
        PyErr_NoMemory();
        return -1;
    }
    
    /* Convert Python list to C array */
    for (Py_ssize_t i = 0; i < size; i++) {
        PyObject *item = PyList_GetItem(list, i);  /* Borrowed reference */
        if (!PyFloat_Check(item) && !PyLong_Check(item)) {
            free(array);
            PyErr_SetString(PyExc_TypeError, "List items must be numbers");
            return -1;
        }
        array[i] = PyFloat_AsDouble(item);
        if (PyErr_Occurred()) {
            free(array);
            return -1;
        }
    }
    
    *out_array = array;
    return (int)size;
}

/*
 * Function: min_temp(array)
 * Returns: Minimum temperature value
 * Time Complexity: O(n) - single pass through array
 * Space Complexity: O(1) - constant extra space
 */
static PyObject *temperature_min_temp(PyObject *self, PyObject *args) {
    PyObject *list;
    if (!PyArg_ParseTuple(args, "O", &list)) {
        return NULL;
    }
    
    double *array;
    int size = parse_float_array(list, &array);
    if (size < 0) {
        return NULL;  /* Error already set */
    }
    
    /* Find minimum value */
    double min_val = array[0];
    for (int i = 1; i < size; i++) {
        if (array[i] < min_val) {
            min_val = array[i];
        }
    }
    
    free(array);
    return PyFloat_FromDouble(min_val);
}

/*
 * Function: max_temp(array)
 * Returns: Maximum temperature value
 * Time Complexity: O(n) - single pass through array
 * Space Complexity: O(1) - constant extra space
 */
static PyObject *temperature_max_temp(PyObject *self, PyObject *args) {
    PyObject *list;
    if (!PyArg_ParseTuple(args, "O", &list)) {
        return NULL;
    }
    
    double *array;
    int size = parse_float_array(list, &array);
    if (size < 0) {
        return NULL;
    }
    
    /* Find maximum value */
    double max_val = array[0];
    for (int i = 1; i < size; i++) {
        if (array[i] > max_val) {
            max_val = array[i];
        }
    }
    
    free(array);
    return PyFloat_FromDouble(max_val);
}

/*
 * Function: avg_temp(array)
 * Returns: Average (mean) temperature
 * Time Complexity: O(n) - single pass for sum, O(1) for division
 * Space Complexity: O(1) - constant extra space
 */
static PyObject *temperature_avg_temp(PyObject *self, PyObject *args) {
    PyObject *list;
    if (!PyArg_ParseTuple(args, "O", &list)) {
        return NULL;
    }
    
    double *array;
    int size = parse_float_array(list, &array);
    if (size < 0) {
        return NULL;
    }
    
    /* Calculate sum */
    double sum = 0.0;
    for (int i = 0; i < size; i++) {
        sum += array[i];
    }
    
    double average = sum / size;
    
    free(array);
    return PyFloat_FromDouble(average);
}

/*
 * Function: variance_temp(array)
 * Returns: Sample variance of temperature readings
 * Formula: Σ(x_i - mean)² / (n - 1)
 * Time Complexity: O(n) - two passes (mean, then variance)
 * Space Complexity: O(1) - constant extra space
 * 
 * Note: Uses sample variance (n-1 denominator) rather than
 *       population variance (n denominator)
 */
static PyObject *temperature_variance_temp(PyObject *self, PyObject *args) {
    PyObject *list;
    if (!PyArg_ParseTuple(args, "O", &list)) {
        return NULL;
    }
    
    double *array;
    int size = parse_float_array(list, &array);
    if (size < 0) {
        return NULL;
    }
    
    if (size < 2) {
        free(array);
        PyErr_SetString(PyExc_ValueError, 
            "Variance requires at least 2 data points");
        return NULL;
    }
    
    /* First pass: Calculate mean */
    double sum = 0.0;
    for (int i = 0; i < size; i++) {
        sum += array[i];
    }
    double mean = sum / size;
    
    /* Second pass: Calculate sum of squared differences */
    double sum_squared_diff = 0.0;
    for (int i = 0; i < size; i++) {
        double diff = array[i] - mean;
        sum_squared_diff += diff * diff;
    }
    
    /* Sample variance uses (n-1) denominator */
    double variance = sum_squared_diff / (size - 1);
    
    free(array);
    return PyFloat_FromDouble(variance);
}

/*
 * Function: count_readings(array)
 * Returns: Number of temperature readings
 * Time Complexity: O(1) - just returns list size
 * Space Complexity: O(1) - constant extra space
 */
static PyObject *temperature_count_readings(PyObject *self, PyObject *args) {
    PyObject *list;
    if (!PyArg_ParseTuple(args, "O", &list)) {
        return NULL;
    }
    
    if (!PyList_Check(list)) {
        PyErr_SetString(PyExc_TypeError, "Argument must be a list");
        return NULL;
    }
    
    Py_ssize_t size = PyList_Size(list);
    return PyLong_FromLong((long)size);
}

/*
 * Method Definitions
 * Associates Python function names with C functions
 */
static PyMethodDef TemperatureMethods[] = {
    {"min_temp", temperature_min_temp, METH_VARARGS,
     "Returns the minimum temperature from the array.\n\n"
     "Args:\n"
     "    array (list): List of temperature readings (floats)\n\n"
     "Returns:\n"
     "    float: Minimum temperature value\n\n"
     "Time Complexity: O(n)"},
    
    {"max_temp", temperature_max_temp, METH_VARARGS,
     "Returns the maximum temperature from the array.\n\n"
     "Args:\n"
     "    array (list): List of temperature readings (floats)\n\n"
     "Returns:\n"
     "    float: Maximum temperature value\n\n"
     "Time Complexity: O(n)"},
    
    {"avg_temp", temperature_avg_temp, METH_VARARGS,
     "Returns the average (mean) temperature.\n\n"
     "Args:\n"
     "    array (list): List of temperature readings (floats)\n\n"
     "Returns:\n"
     "    float: Average temperature value\n\n"
     "Time Complexity: O(n)"},
    
    {"variance_temp", temperature_variance_temp, METH_VARARGS,
     "Returns the sample variance of temperature readings.\n\n"
     "Args:\n"
     "    array (list): List of temperature readings (floats)\n\n"
     "Returns:\n"
     "    float: Sample variance\n\n"
     "Formula: Σ(x_i - mean)² / (n - 1)\n"
     "Time Complexity: O(n) with two passes"},
    
    {"count_readings", temperature_count_readings, METH_VARARGS,
     "Returns the number of temperature readings.\n\n"
     "Args:\n"
     "    array (list): List of temperature readings\n\n"
     "Returns:\n"
     "    int: Number of readings\n\n"
     "Time Complexity: O(1)"},
    
    {NULL, NULL, 0, NULL}  /* Sentinel */
};

/*
 * Module Definition
 */
static struct PyModuleDef temperaturemodule = {
    PyModuleDef_HEAD_INIT,
    "temperature",     /* Module name */
    "Temperature statistics module implemented in C for performance.\n\n"
    "Provides functions for analyzing temperature sensor data:\n"
    "- min_temp(): Minimum value\n"
    "- max_temp(): Maximum value\n"
    "- avg_temp(): Average/mean value\n"
    "- variance_temp(): Sample variance\n"
    "- count_readings(): Count of readings\n\n"
    "All functions accept a list of numeric values.",
    -1,  /* Size of per-interpreter state, -1 means module keeps state in globals */
    TemperatureMethods
};

/*
 * Module Initialization Function
 * Called when module is imported in Python
 */
PyMODINIT_FUNC PyInit_temperature(void) {
    return PyModule_Create(&temperaturemodule);
}
