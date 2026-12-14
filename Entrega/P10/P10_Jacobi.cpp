// ============================================================================
// COMPUTACION II  |  PRACTICA 11: Diagonalizacion por Jacobi. Modos normales
// Edificio de 4 plantas (4 masas y 4 muelles acoplados):  M X'' + K X = 0
//   =>  X'' + Kr X = 0,   Kr = M^-1 K   (simetrica, se diagonaliza con Jacobi)
// Autor: Cesar Acosta Martinez
// Estructura:  1. Auxiliares   2. Vectores   3. Matrices   4. Modelo fisico
//              5. Factorizacion LU (inversa)   6. Diagonalizacion (Jacobi)
//              7. Programa principal
// ============================================================================
#include <iostream>
#include <iomanip>
#include <cmath>
#include <cstdlib>

using namespace std;

// ------------------------------- Prototipos ---------------------------------
// 1. Auxiliares
void print_error(const char* mensaje, const char* detalle = NULL);
void print_warning(const char* mensaje, const char* detalle = NULL);
void print_error_dim(const char* mensaje, int fa, int ca, int fb, int cb);
void intercambiar_elem(double &a, double &b);
// 2. Vectores
double* full_vect(int n, double val);
double* ones_vect(int n);
double* prod_esc_vect(double *a, double k, int n);
void    print_vect(double *a, int n, const char* nombre = "ans");
// 3. Matrices
double** gen_mat(int f, int c);
void     del_mat(double **M, int f);
double** coppy_mat(double **M, int f, int c);
double** zeros_mat(int f, int c);
double** ones_mat(int f, int c);
double** eye_mat(int n);
double** prod_esc_mat(double **A, double k, int f, int c);
double** prod_mat(double **A, double **B, int fa, int ca, int fb, int cb);
double** trasp_mat(double **A, int f, int c);
bool     is_symmetric_mat(double **A, int n, double tolerancia);
double*  get_diag_mat(double **A, int n);
void     print_mat(double **M, int f, int c, const char* nombre = "ans");
// 4. Modelo fisico
double** KK(double *k, int n);
// 5. LU
void     lu_forma1(double **A, int n, double **L, double **U);
double   det_lu(double **A, int n);
double** inv_lu(double **A, int n);
// 6. Diagonalizacion
void sort_eig(double *L, double **U, int n);
void sort_eig_creciente(double *L, double **U, int n);
int  jacobi_eig(double **A, int n, double *&L, double **&U, bool calc_autoval,
                bool calc_autovec, bool ordenar, double tol, int max_iter);

// ============================================================================
// 7. PROGRAMA PRINCIPAL
// ============================================================================
int main() {
    const int n = 4;
    cout << setprecision(10);

    // --- Datos del problema: m_i = 4000 kg, k_i = 5000 N/m ------------------
    double **M  = prod_esc_mat(eye_mat(n), 4.0e3, n, n);   // matriz de masas
    double  *k  = prod_esc_vect(ones_vect(n), 5.0e3, n);   // rigideces k_1..k_4
    double **K  = KK(k, n);                                // matriz de rigidez
    double **Mi = inv_lu(M, n);                            // M^-1 (por LU)
    double **Kr = prod_mat(Mi, K, n, n, n, n);             // Kr = M^-1 K

    print_mat(K,  n, n, "K  [N/m]");
    print_mat(Kr, n, n, "Kr = M^-1 K  [1/s^2]");

    // --- Diagonalizacion por Jacobi ------------------------------------------
    double *L; double **U;
    int n_rot = jacobi_eig(Kr, n, L, U, true, true, true, 1e-12, 10000);
    if (n_rot < 0) return 1;
    sort_eig_creciente(L, U, n);   // modo 1 = el de menor frecuencia
    cout << "Rotaciones de Jacobi: " << n_rot << endl;

    print_vect(L, n, "Autovalores lambda = w^2 [1/s^2]");
    print_mat(U, n, n, "Autovectores (columnas = modos normales)");

    // --- Frecuencias y periodos ---------------------------------------------
    const double PI = 4.0 * atan(1.0);
    cout << "\nModo   w [rad/s]        f [Hz]           T [s]" << endl;
    for (int i = 0; i < n; i++) {
        double w = sqrt(L[i]);
        cout << "  " << i + 1 << "    " << setw(13) << w << "    " << setw(13) << w / (2 * PI)
             << "    " << setw(13) << 2 * PI / w << endl;
    }

    // --- Comprobaciones: ||Kr u - lambda u|| y ortogonalidad U^T U = I -------
    double **Ut = trasp_mat(U, n, n);
    double **UtU = prod_mat(Ut, U, n, n, n, n);
    double **KrU = prod_mat(Kr, U, n, n, n, n);
    double err_res = 0.0, err_orto = 0.0;
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++) {
            err_res  = fmax(err_res,  fabs(KrU[i][j] - U[i][j] * L[j]));
            err_orto = fmax(err_orto, fabs(UtU[i][j] - (i == j ? 1.0 : 0.0)));
        }
    cout << "\nmax |Kr U - U L|  = " << err_res << endl;
    cout << "max |U^T U - I|   = " << err_orto << endl;

    // --- Liberar memoria -----------------------------------------------------
    del_mat(M, n); del_mat(K, n); del_mat(Mi, n); del_mat(Kr, n); del_mat(U, n);
    del_mat(Ut, n); del_mat(UtU, n); del_mat(KrU, n);
    delete[] k; delete[] L;
    return 0;
}

// ============================================================================
// 1. AUXILIARES
// ============================================================================
void print_error(const char* mensaje, const char* detalle) {
    cout << "[ERROR]: " << mensaje;
    if (detalle != NULL) cout << " (" << detalle << ")";
    cout << endl;
}

void print_warning(const char* mensaje, const char* detalle) {
    cout << "[AVISO]: " << mensaje;
    if (detalle != NULL) cout << " (" << detalle << ")";
    cout << endl;
}

void print_error_dim(const char* mensaje, int fa, int ca, int fb, int cb) {
    cout << "[ERROR]: " << mensaje << " (" << fa << "x" << ca << ") * (" << fb << "x" << cb << ")" << endl;
}

void intercambiar_elem(double &a, double &b) {
    double temp = a; a = b; b = temp;
}

// ============================================================================
// 2. VECTORES
// ============================================================================
double* full_vect(int n, double val) {
    double *c = new double[n];
    for (int i = 0; i < n; i++) c[i] = val;
    return c;
}

double* ones_vect(int n) { return full_vect(n, 1.0); }

double* prod_esc_vect(double *a, double k, int n) {
    double *c = new double[n];
    for (int i = 0; i < n; i++) c[i] = k * a[i];
    return c;
}

void print_vect(double *a, int n, const char* nombre) {
    cout << nombre << " = [ ";
    for (int i = 0; i < n; i++) cout << a[i] << (i < n - 1 ? ", " : " ");
    cout << "]" << endl;
}

// ============================================================================
// 3. MATRICES
// ============================================================================
// Reserva una matriz f x c (sin inicializar)
double** gen_mat(int f, int c) {
    double **M = new double*[f];
    for (int i = 0; i < f; i++) M[i] = new double[c];
    return M;
}

// Libera la memoria de una matriz de f filas
void del_mat(double **M, int f) {
    for (int i = 0; i < f; i++) delete[] M[i];
    delete[] M;
}

double** coppy_mat(double **M, int f, int c) {
    double **Mc = gen_mat(f, c);
    for (int i = 0; i < f; i++)
        for (int j = 0; j < c; j++) Mc[i][j] = M[i][j];
    return Mc;
}

double** zeros_mat(int f, int c) {
    double **M = gen_mat(f, c);
    for (int i = 0; i < f; i++)
        for (int j = 0; j < c; j++) M[i][j] = 0.0;
    return M;
}

double** ones_mat(int f, int c) {
    double **M = gen_mat(f, c);
    for (int i = 0; i < f; i++)
        for (int j = 0; j < c; j++) M[i][j] = 1.0;
    return M;
}

double** eye_mat(int n) {
    double **M = zeros_mat(n, n);
    for (int i = 0; i < n; i++) M[i][i] = 1.0;
    return M;
}

double** prod_esc_mat(double **A, double k, int f, int c) {
    double **M = gen_mat(f, c);
    for (int i = 0; i < f; i++)
        for (int j = 0; j < c; j++) M[i][j] = k * A[i][j];
    return M;
}

double** prod_mat(double **A, double **B, int fa, int ca, int fb, int cb) {
    if (ca != fb) {
        print_error_dim("Dimensiones incompatibles en el producto", fa, ca, fb, cb);
        return NULL;
    }
    double **P = gen_mat(fa, cb);
    for (int i = 0; i < fa; i++)
        for (int j = 0; j < cb; j++) {
            double s = 0.0;
            for (int l = 0; l < ca; l++) s += A[i][l] * B[l][j];
            P[i][j] = s;
        }
    return P;
}

double** trasp_mat(double **A, int f, int c) {
    double **T = gen_mat(c, f);
    for (int i = 0; i < f; i++)
        for (int j = 0; j < c; j++) T[j][i] = A[i][j];
    return T;
}

bool is_symmetric_mat(double **A, int n, double tolerancia) {
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++)
            if (fabs(A[i][j] - A[j][i]) > tolerancia) return false;
    return true;
}

double* get_diag_mat(double **A, int n) {
    double *d = new double[n];
    for (int i = 0; i < n; i++) d[i] = A[i][i];
    return d;
}

void print_mat(double **M, int f, int c, const char* nombre) {
    cout << nombre << " =" << endl << "[" << endl;
    for (int i = 0; i < f; i++) {
        cout << " ";
        for (int j = 0; j < c; j++) cout << M[i][j] << (j < c - 1 ? ", " : " ");
        cout << (i < f - 1 ? ";" : "") << endl;
    }
    cout << "]" << endl;
}

// ============================================================================
// 4. MODELO FISICO
// ============================================================================
// Matriz de rigidez K de n masas en cadena. El muelle k[0] une la primera masa
// al suelo y k[i] une la masa i-1 con la masa i; la ultima planta (techo) solo
// tiene el muelle k[n-1] por debajo. Ecuacion de la planta i (0-indexado):
//   m x_i'' = -k[i](x_i - x_{i-1}) + k[i+1](x_{i+1} - x_i)    (x_{-1} = 0)
//   => K[i][i-1] = -k[i],  K[i][i] = k[i] + k[i+1] (i<n-1),  K[i][i+1] = -k[i+1]
//   => en la ultima fila  K[n-1][n-1] = k[n-1]  (no hay muelle por encima).
double** KK(double *k, int n) {
    double **K = zeros_mat(n, n);
    for (int i = 0; i < n; i++) {
        if (i > 0)     K[i][i - 1] = -k[i];
        if (i < n - 1) { K[i][i] = k[i] + k[i + 1]; K[i][i + 1] = -k[i + 1]; }
        else             K[i][i] = k[i];
    }
    return K;
}

// ============================================================================
// 5. FACTORIZACION LU (Doolittle) E INVERSA
// ============================================================================
// A = L*U con diagonal de L igual a 1. L y U deben crearse antes con zeros_mat.
void lu_forma1(double **A, int n, double **L, double **U) {
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            double sum = 0.0;
            if (i <= j) {
                for (int l = 0; l < i; l++) sum += L[i][l] * U[l][j];
                U[i][j] = A[i][j] - sum;
                L[i][j] = (i == j) ? 1.0 : 0.0;
            } else {
                for (int l = 0; l < j; l++) sum += L[i][l] * U[l][j];
                if (U[j][j] == 0.0) print_warning("Cero en la diagonal de U: la factorizacion LU puede fallar.");
                L[i][j] = (A[i][j] - sum) / U[j][j];
                U[i][j] = 0.0;
            }
        }
    }
}

// det(A) = producto de la diagonal de U
double det_lu(double **A, int n) {
    double **L = zeros_mat(n, n), **U = zeros_mat(n, n);
    lu_forma1(A, n, L, U);
    double det = 1.0;
    for (int i = 0; i < n; i++) det *= U[i][i];
    del_mat(L, n); del_mat(U, n);
    return det;
}

// Inversa resolviendo A x = e_j (sustitucion progresiva y regresiva)
double** inv_lu(double **A, int n) {
    if (fabs(det_lu(A, n)) < 1e-12) {
        print_error("No tiene inversa: matriz singular o determinante cero.");
        return NULL;
    }
    double **L = zeros_mat(n, n), **U = zeros_mat(n, n);
    lu_forma1(A, n, L, U);
    double **Inv = gen_mat(n, n);
    double *z = new double[n], *x = new double[n];
    for (int col = 0; col < n; col++) {
        for (int i = 0; i < n; i++) {                  // L z = e_col
            double s = 0.0;
            for (int j = 0; j < i; j++) s += L[i][j] * z[j];
            z[i] = (i == col ? 1.0 : 0.0) - s;
        }
        for (int i = n - 1; i >= 0; i--) {             // U x = z
            double s = 0.0;
            for (int j = i + 1; j < n; j++) s += U[i][j] * x[j];
            x[i] = (z[i] - s) / U[i][i];
        }
        for (int i = 0; i < n; i++) Inv[i][col] = x[i];
    }
    del_mat(L, n); del_mat(U, n); delete[] z; delete[] x;
    return Inv;
}

// ============================================================================
// 6. DIAGONALIZACION: METODO DE JACOBI
// ============================================================================
// Ordena L por |valor| decreciente y permuta las columnas de U (U puede ser NULL)
void sort_eig(double *L, double **U, int n) {
    for (int i = 0; i < n - 1; i++) {
        int m = i;
        for (int j = i + 1; j < n; j++) if (fabs(L[j]) > fabs(L[m])) m = j;
        if (m != i) {
            intercambiar_elem(L[i], L[m]);
            if (U != NULL) for (int k = 0; k < n; k++) intercambiar_elem(U[k][i], U[k][m]);
        }
    }
}

// Ordena L de menor a mayor valor y permuta las columnas de U (U puede ser NULL)
void sort_eig_creciente(double *L, double **U, int n) {
    for (int i = 0; i < n - 1; i++) {
        int m = i;
        for (int j = i + 1; j < n; j++) if (L[j] < L[m]) m = j;
        if (m != i) {
            intercambiar_elem(L[i], L[m]);
            if (U != NULL) for (int k = 0; k < n; k++) intercambiar_elem(U[k][i], U[k][m]);
        }
    }
}

// Jacobi para matrices simetricas: en cada paso se anula el mayor elemento
// fuera de la diagonal con una rotacion plana R_ij(theta), tg(2 theta) = 2 a_ij/(a_ii - a_jj),
// hasta que todos sean menores que tol. B <- R^T B R,  V <- V R.
// Devuelve el numero de rotaciones, o -1 si A no es simetrica. A no se modifica.
//   L: autovalores (new[])   U: autovectores en COLUMNAS (new[])
int jacobi_eig(double **A, int n, double *&L, double **&U, bool calc_autoval,
               bool calc_autovec, bool ordenar, double tol, int max_iter) {
    L = NULL; U = NULL;
    if (!calc_autoval && !calc_autovec) {
        print_warning("jacobi_eig: no se pidio nada que calcular.");
        return 0;
    }
    if (!is_symmetric_mat(A, n, 1e-10)) {
        print_error("jacobi_eig: la matriz debe ser simetrica");
        return -1;
    }
    double **B = coppy_mat(A, n, n);
    double **V = calc_autovec ? eye_mat(n) : NULL;
    int n_rot = 0;

    while (n > 1) {
        // mayor elemento (en valor absoluto) por encima de la diagonal
        int i = 0, j = 1;
        double mx = 0.0;
        for (int ib = 0; ib < n; ib++)
            for (int jb = ib + 1; jb < n; jb++)
                if (fabs(B[ib][jb]) > mx) { mx = fabs(B[ib][jb]); i = ib; j = jb; }
        if (mx < tol) break;
        if (n_rot >= max_iter) { print_warning("jacobi_eig alcanzo max_iter sin converger."); break; }

        // angulo de rotacion (pi/4 si a_ii = a_jj)
        double theta;
        if (fabs(B[i][i] - B[j][j]) < 1e-14 * (fabs(B[i][i]) + fabs(B[j][j])) + 1e-300) theta = atan(1.0);
        else theta = 0.5 * atan(2.0 * B[i][j] / (B[i][i] - B[j][j]));
        double si = sin(theta), co = cos(theta);

        if (V != NULL)                                 // V = V R
            for (int k = 0; k < n; k++) {
                double vki = V[k][i];
                V[k][i] =  vki * co + V[k][j] * si;
                V[k][j] = -vki * si + V[k][j] * co;
            }
        for (int k = 0; k < n; k++)                    // B = R^T B R
            if (k != i && k != j) {
                double bki = B[k][i];
                B[k][i] =  bki * co + B[k][j] * si;
                B[k][j] = -bki * si + B[k][j] * co;
                B[i][k] = B[k][i];
                B[j][k] = B[k][j];
            }
        double aii = B[i][i], ajj = B[j][j], aij = B[i][j];
        B[i][i] = aii * co * co + ajj * si * si + 2.0 * aij * si * co;
        B[j][j] = aii * si * si + ajj * co * co - 2.0 * aij * si * co;
        B[i][j] = 0.0; B[j][i] = 0.0;
        n_rot++;
    }
    double *Ld = get_diag_mat(B, n);
    del_mat(B, n);
    if (ordenar) sort_eig(Ld, V, n);
    U = V;
    if (calc_autoval) L = Ld; else delete[] Ld;
    return n_rot;
}
