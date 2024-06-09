#include <Python.h>

int set_path()
{
    PyObject *sys = PyImport_ImportModule("sys");
    if (sys == NULL) { PyErr_Print(); return 1;}
    PyObject *path = PyObject_GetAttrString(sys, "path");
    if (path == NULL) { PyErr_Print(); return 1;}
    Py_DECREF(sys);
    PyList_Append(path, PyUnicode_FromString("."));
    Py_DECREF(path);
    
    return 0;
}

PyObject *load_entity(char *entityName) 
{
    // Load Module
    PyObject *module = PyImport_ImportModule(entityName);
    if (module == NULL) { PyErr_Print(); return NULL; }
    
    // Get Module Dictionary
    PyObject *dict = PyModule_GetDict(module);
    if (dict == NULL) { PyErr_Print(); return NULL; }
    Py_DECREF(module);
    
    // Get Module Class
    PyObject *class_id = PyDict_GetItemString(dict, entityName);
    if (class_id == NULL) { PyErr_Print(); return NULL; }
    Py_DECREF(dict);
    
    // Get Entity
    PyObject *pyObject = PyObject_CallObject(class_id, NULL);
    if (pyObject == NULL) { PyErr_Print(); return NULL;}
    Py_DECREF(class_id);

    return pyObject;
}
