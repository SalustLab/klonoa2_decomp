#ifndef AB_UTIL_H
#define AB_UTIL_H

#include "abe.h"

#ifdef __cplusplus

extern "C" {
#include "okanoyo/okio.h"
}

class Heap {
public:
    template<class T> static void Delete(T *ptr) {
        freemem(ptr);
    }
};

template<class T> void abEraseObjwork(T *objw);

template <typename T>
class CVector {
public:
	union {
        T x;
        T r;
        T s;
        T u;
    };

	union{
        T y;
        T g;
        T t;
        T v;
    };

	union {
        T z;
        T b;
        T q;
    };

	union {
        f32 w;
        f32 a;
    };
	
	CVector<T>& operator=(const CVector &v) { // const: the demo's stabs give __as__t7CVector1ZfRCt7CVector1Zf
        x = v.x;
        y = v.y;
        z = v.z;
        w = v.w;
    }

	CVector() {
        x = T();
        y = T();
        z = T();
        w = T();
    }

	CVector(T v0) {
        x = v0;
        y = T();
        z = T();
        w = T();
    }

	CVector(T v0, T v1) {
        x = v0;
        y = v1;
        z = T();
        w = T();
    }

	CVector(T v0, T v1, T v2) {
        x = v0;
        y = v1;
        z = v2;
        w = T();
    }

	CVector(T v0, T v1, T v2, T v3) {
        x = v0;
        y = v1;
        z = v2;
        w = v3;
    }

	CVector<T>& Set(T v0, T v1, T v2, T v3) {
        x = v0;
        y = v1;
        z = v2;
        w = v3;
    }

	T& operator[](s32 index) {
        switch (index) {
            case 0: return x;
            case 1: return y;
            case 2: return z;
            case 3: return w;
        }
    }

	// T* operator float *();
};

// Signatures from the demo's stabs (__vc__t7CMatrix1Zfi, __opPt7CVector1Zf__t7CMatrix1Zf,
// __opPA3_f__t7CMatrix1Zf). The operator= and the two constructors the stabs also list are the ones
// the compiler declares implicitly: ee-gcc 2.9 lists those the same way under -gstabs+.
template <typename T>
class CMatrix {
private:
	/* 0x00 */ CVector<T> m_matrix[4];
	
public:
	typedef T ROW[4]; // a conversion function cannot name T (*)[4] directly

	CVector<T>& operator[](s32 index);
	operator CVector<T> *();
	operator ROW *();
};

typedef CVector<s32> CIVector;
typedef CVector<f32> CFVector;
typedef CMatrix<f32> CFMatrix;

#endif

extern s32 MfifoOn;

#endif
