// OpenCV 5.0.0's static dnn references MlasHGemmSupported() but only defines it for ARM:
// on x86 the link fails ("undefined reference") unless unused sections are garbage-collected,
// which not every consumer (e.g. cgo) does. Provide the answer OpenCV would give there:
// half-precision GEMM is not supported, so dnn uses its generic path.
#if defined(__x86_64__) || defined(__i386__) || defined(_M_X64)
enum CBLAS_TRANSPOSE { CblasNoTrans = 111, CblasTrans = 112, CblasConjTrans = 113 };

__attribute__((weak)) bool MlasHGemmSupported(CBLAS_TRANSPOSE, CBLAS_TRANSPOSE) { return false; }
#endif
