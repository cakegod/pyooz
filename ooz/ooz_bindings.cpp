#define PY_SSIZE_T_CLEAN
#include <Python.h>

#include <climits>
#include <new>
#include <vector>

int Kraken_Decompress(const uint8_t *src, size_t src_len, uint8_t *dst,
                      size_t dst_len);

static PyObject* ooz_decompress(PyObject* self, PyObject* args) {
    char const* src_data;
    Py_ssize_t src_len;
    Py_ssize_t dst_len;

    if (!PyArg_ParseTuple(args, "y#n", &src_data, &src_len, &dst_len)) {
        return nullptr;
    }
    // The decoder accumulates its output offset in a signed int.
    if (dst_len < 0 || dst_len > INT_MAX) {
        PyErr_SetString(PyExc_ValueError, "Invalid decompressed size");
        return nullptr;
    }
    if (dst_len && src_len < 2) {
        PyErr_SetString(PyExc_RuntimeError, "Missing block header");
        return nullptr;
    }
    try {
        // args owns bytes for the entire call. Snapshot other buffer exporters.
        const auto *src = reinterpret_cast<const uint8_t *>(src_data);
        std::vector<uint8_t> copy;
        if (!PyBytes_Check(PyTuple_GetItem(args, 0))) {
            copy.assign(src, src + src_len);
            src = copy.data();
        }
        // Kraken may write 64 bytes past the logical end of the output.
        std::vector<uint8_t> dst(static_cast<size_t>(dst_len) + 64);
        int rc;
        Py_BEGIN_ALLOW_THREADS
        try {
            rc = Kraken_Decompress(src, src_len, dst.data(), dst_len);
        } catch (...) {
            Py_BLOCK_THREADS
            throw;
        }
        Py_END_ALLOW_THREADS
        if (rc != dst_len) {
            PyErr_SetString(PyExc_RuntimeError, "Could not decompress requested amount");
            return nullptr;
        }
        return PyBytes_FromStringAndSize(reinterpret_cast<const char *>(dst.data()), dst_len);
    } catch (const std::bad_alloc &) {
        return PyErr_NoMemory();
    } catch (...) {
        PyErr_SetString(PyExc_RuntimeError, "Native decompression failed");
        return nullptr;
    }
}

static PyMethodDef OozMethods[] = {
    {"decompress", ooz_decompress, METH_VARARGS, "Decompress a block of data."},
    {nullptr, nullptr, 0, nullptr},
};

static char const* ooz_doc = "Bindings for ooz.";

static int ooz_exec(PyObject *module) {
    return PyModule_AddIntConstant(module, "RELEASES_GIL", 1);
}

static PyModuleDef_Slot slots[] = {
    {Py_mod_exec, reinterpret_cast<void *>(ooz_exec)},
#ifdef Py_GIL_DISABLED
    {Py_mod_gil, Py_MOD_GIL_NOT_USED},
#endif
    {0, nullptr},
};

static struct PyModuleDef oozmodule = {
    PyModuleDef_HEAD_INIT,
    "ooz",
    ooz_doc,
    0,
    OozMethods,
    slots,
};

PyMODINIT_FUNC
PyInit_ooz(void) {
    return PyModuleDef_Init(&oozmodule);
}
