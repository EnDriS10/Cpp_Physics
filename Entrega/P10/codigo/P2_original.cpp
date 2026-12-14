#include <iostream>
#include <cmath>
#include <iomanip>

using namespace std;

void print_error(const char* mensaje, const char* detalle = NULL);
void print_error_int(const char* mensaje, int valor);
void print_warning(const char* mensaje, const char* detalle = NULL);
void print_error_dim(const char* mensaje, int fa, int ca, int fb, int cb);

double** KK(double *k ,int n);
double** gen_mat(double **M, int f, int c);
double** eye_mat(int n);
double** prod_esc_mat(double **A, double k, int f, int c);
double** zeros_mat(int f, int c);
double** ones_mat(int f, int c);
double* prod_esc_vect(double *a,double k ,int n);
double* full_vect(int n, double val);
double* ones_vect(int n);
void lu_forma1(double **A, int n, double **L, double **U) ;
double det_lu(double **A, int n);
double** inv_lu(double **A, int n);
double** prod_mat(double **A, double **B, int fa, int ca, int fb, int cb);
void print_mat(double **M, int f, int c, const char* nombre = "ans");
void print_vect(double *a, int n, const char* nombre = "ans");
void del_mat(double **M, int f);
double** coppy_mat(double **M, int f, int c) ;

double** qr_triang_q_mat(double **A, int n, double tol, int max_iter, bool usar_hess, double **&Q_acum, int &iter_out);
double* qr_eig_vec(double **A, int n, double tol, int max_iter, bool usar_hess, double **&evecs, int &iter_out);

int main() {
	int n=4;
	double **M = prod_esc_mat(eye_mat(n), 4e3, n, n) ; double **K = zeros_mat(n,n); double **Kr = ones_mat(n,n); double **U = zeros_mat(n,n);
	double *k = prod_esc_vect(ones_vect(n), 5e3 ,n);
	double *L = new double[n]; int iter = 0 ;
	
	K= KK(k ,n);
	Kr=prod_mat(inv_lu(M, n), K, n, n,n,n);
	
	L = qr_eig_vec(Kr, n, 1e-10, 2e3, true, U, iter);

    print_mat(K, n, n, "Kr ");               
	print_mat(U, n, n, "EigenVectors");
	print_vect(L, n, "eigenAguacates");

	del_mat(M, n); del_mat(K, n); del_mat(Kr, n); del_mat(U, n);
	delete[] k; delete[] L;
	
	return 0;
}


//==========================================================================
// ========================== FUNCIONES ====================================
//==========================================================================

// ========================== Auxiliares ===================================

void print_error(const char* mensaje, const char* detalle) {
    cout << "[ERROR]: " << mensaje;
    if (detalle != NULL) cout << " (" << detalle << ")";
    cout << endl;
}

void print_error_int(const char* mensaje, int valor) {
    cout << "[ERROR]: " << mensaje << ": " << valor << endl;
}

void print_warning(const char* mensaje, const char* detalle) {
    cout << "[AVISO]: " << mensaje;
    if (detalle != NULL) cout << " (" << detalle << ")";
    cout << endl;
}

void print_error_dim(const char* mensaje, int fa, int ca, int fb, int cb) {
    cout << "[ERROR]: " << mensaje
         << " (" << fa << "x" << ca << ") * (" << fb << "x" << cb << ")" << endl;
}

// ========================== Auxiliares ===================================
double** KK(double *k ,int n) {
    double **M;
    M =  zeros_mat(n,n);
    for (int i = 0; i < n; i++) {
    	if (i > 0){ M[i][i-1] = -k[i];}
    		if (i < n-1){ M[i][i] = k[i+1]+k[i];
					M[i][i+1] = -k[i+1];}
        }
    return M;
}
double** gen_mat(double **M, int f, int c){
	/* en el programa principal si queremos crear (reservar memoria) para la matriz B. 
   		double **B;
   		B=crearmatriz(B,fb,cb);
   	donde fb es el numero de filas de B y cb el numero de columnas de B
	*/
    M = new double * [f];
    	for (int i = 0; i < f; i++) { M[i] = new double[c];}
     return M;
}

double** eye_mat(int n) {
    double **M;
    M = gen_mat(M, n, n);
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            if (i == j) M[i][j] = 1.0;
            else M[i][j] = 0.0;
        }
    }
    return M;
}

double** prod_esc_mat(double **A, double k, int f, int c) {
    double **M;
    M = gen_mat(M, f, c);
    for (int i = 0; i < f; i++) {
        for (int j = 0; j < c; j++) {
            M[i][j] = k * A[i][j];
        }
    }
    return M;
}

double** zeros_mat(int f, int c) {
    double **M;
    M = gen_mat(M, f, c);
    for (int i = 0; i < f; i++) {
        for (int j = 0; j < c; j++) {
            M[i][j] = 0.0;
        }
    }
    return M;
}

double** ones_mat(int f, int c) {
    double **M;
    M = gen_mat(M, f, c);
    for (int i = 0; i < f; i++) {
        for (int j = 0; j < c; j++) {
            M[i][j] = 1.0;
        }
    }
    return M;
}

   double* prod_esc_vect(double *a,double k ,int n) {
   		double *c ;		c=new double [n]; 
   		for ( int i = 0; i<n ; i++){
		c[i] = k*a[i];
		}    
        return c; 
    }
    
    double* full_vect(int n, double val) {
    double *c = new double[n];
    for (int i = 0; i < n; i++) c[i] = val;
    return c;
}

	double* ones_vect(int n) { 
		double *c = full_vect(n,1.0); 
    return c; 
}

// Factorizaci�n LU (Forma 1 - Descomposici�n de Doolittle)
// Las matrices L y U deben estar pre-creadas con zeros_mat(n, n)
// Descripci�n: Factorizacion LU de Doolittle: A = L*U con unos en la diagonal de L (L triangular inferior, U triangular superior). Sirve para resolver varios sistemas con la misma A.
// Condiciones: A cuadrada y con menores principales no nulos (si aparece un cero en la diagonal de U avisa: habria que pivotar). L y U se crean antes con zeros_mat(n, n).
void lu_forma1(double **A, int n, double **L, double **U) {
    /*
    Ejemplo de uso:
        double Ad[9] = {2, 1, 1, 4, 3, 3, 8, 7, 9};
        double **A = zeros_mat(3, 3);
        for (int i = 0; i < 9; i++) A[i / 3][i % 3] = Ad[i];
        double **L = zeros_mat(3, 3), **U = zeros_mat(3, 3);
        lu_forma1(A, 3, L, U);
        // Resultado: L = [1, 0, 0; 2, 1, 0; 4, 3, 1] , U = [2, 1, 1; 0, 1, 1; 0, 0, 2]
    */
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            if (i <= j) {
                // Elementos de U (diagonal y por encima)
                double sum = 0.0;
                for (int k = 0; k < i; k++) sum += L[i][k] * U[k][j];
                U[i][j] = A[i][j] - sum;

                // Diagonal de L es 1.0 (Doolittle)
                if (i == j) L[i][j] = 1.0; 
                else L[i][j] = 0.0;
            } else {
                // Elementos de L (por debajo de la diagonal)
                double sum = 0.0;
                for (int k = 0; k < j; k++) sum += L[i][k] * U[k][j];
                
                if (U[j][j] == 0.0) {
                    print_warning("Cero en la diagonal de U. La factorizacion LU puede fallar.");
                }
                L[i][j] = (A[i][j] - sum) / U[j][j];
                U[i][j] = 0.0;
            }
        }
    }
}

// 1B. Determinante usando Factorizaci�n LU (Doolittle)
// Descripci�n: Determinante con la factorizacion LU de Doolittle: det(A) = producto de la diagonal de U (L tiene unos). Condicion: A cuadrada con menores principales no nulos. No modifica A.
double det_lu(double **A, int n) {
    /*
    Ejemplo de uso:
        double Ad[9] = {1, -1, 2, 3, 0, 1, 1, 0, 2};
        double **A = zeros_mat(3, 3);
        for (int i = 0; i < 9; i++) A[i / 3][i % 3] = Ad[i];
        double d = det_lu(A, 3);
        // Resultado: d = 5
    */
    double **L = zeros_mat(n, n);
    double **U = zeros_mat(n, n);
    
    // Llamamos a la funci�n de descomposici�n que creaste antes
    lu_forma1(A, n, L, U); 

    double det = 1.0;
    for (int i = 0; i < n; i++) {
        det *= U[i][i]; // El determinante es el producto de la diagonal de U
    }

    del_mat(L, n);
    del_mat(U, n);
    
    // Si la diagonal tiene ceros absolutos, el det es 0
    if (fabs(det) < 1e-12) return 0.0;
    return det;
}

// 2B. Inversa de una matriz usando Factorizaci�n LU
// Descripci�n: Inversa resolviendo A*x = e_j (columnas de la identidad) con la factorizacion LU, que se calcula una sola vez. Condicion: A cuadrada con det(A) != 0 (si |det| < 1e-12 avisa y devuelve NULL).
double** inv_lu(double **A, int n) {
    if (fabs(det_lu(A, n)) < 1e-12) {
        print_error("No tiene inversa. Matriz singular o determinante cero.");
        return NULL;
    }

    double **L = zeros_mat(n, n);
    double **U = zeros_mat(n, n);
    lu_forma1(A, n, L, U);

    double **Inv = gen_mat(Inv, n, n);
    double *e = new double[n]; // Vector para cada columna de la identidad
    double *z = new double[n]; // Lz = e
    double *x = new double[n]; // Ux = z

    // Calculamos cada columna de la matriz inversa resolviendo LUx = e
    for (int col = 0; col < n; col++) {
        // 1. Generar la columna 'col' de la matriz identidad
        for (int i = 0; i < n; i++) {
            e[i] = (i == col) ? 1.0 : 0.0;
        }

        // 2. Sustituci�n progresiva (Lz = e)
        for (int i = 0; i < n; i++) {
            double sum = 0.0;
            for (int j = 0; j < i; j++) sum += L[i][j] * z[j];
            z[i] = e[i] - sum;
        }

        // 3. Sustituci�n regresiva (Ux = z)
        for (int i = n - 1; i >= 0; i--) {
            double sum = 0.0;
            for (int j = i + 1; j < n; j++) sum += U[i][j] * x[j];
            x[i] = (z[i] - sum) / U[i][i];
        }

        // 4. Guardar el resultado en la columna correspondiente de la matriz inversa
        for (int i = 0; i < n; i++) {
            Inv[i][col] = x[i];
        }
    }

    del_mat(L, n);
    del_mat(U, n);
    delete[] e;
    delete[] z;
    delete[] x;

    return Inv;
}

double** prod_mat(double **A, double **B, int fa, int ca, int fb, int cb) {
    
    // Validar si se pueden multiplicar (Columnas de A == Filas de B)
    if (ca != fb) {
        print_error_dim("No se pueden multiplicar las matrices, dimensiones incompatibles", fa, ca, fb, cb);
        return NULL; // Retorna nulo si la multiplicaci�n no es v�lida matem�ticamente
    }

    double suma;
    double **Producto;
    
    // Creamos la matriz resultado de tama�o (fa x cb)
    Producto = gen_mat(Producto, fa, cb);

    for (int i = 0; i < fa; i++) {
        for (int j = 0; j < cb; j++) {
            suma = 0.0;
            for (int k = 0; k < ca; k++) { // O 'fb', ya que son iguales
                suma = suma + A[i][k] * B[k][j];
            }
            Producto[i][j] = suma;
        }
    }
    
    return Producto;
}

void print_mat(double **M, int f, int c, const char* nombre) {
    cout << nombre << " =" << endl;
    cout << "[" << endl;
    for (int i = 0; i < f; i++) {
        cout << " "; // Peque�a indentaci�n para las filas
        for (int j = 0; j < c; j++) {
            cout << M[i][j] << (j < c - 1 ? ", " : " ");
        }
        cout << (i < f - 1 ? ";" : "") << endl;
    }
    cout << "]" << endl;
}

void print_vect(double *a, int n, const char* nombre) { 
    cout << nombre << " = [ ";
    for ( int i = 0; i<n ; i++){
        cout << a[i] << (i < n - 1 ? ", " : " ");
    }   
    cout << "]" << endl;
}

void del_mat(double **M, int f){
	/* libera la memoria de la matriz pasada en la llamada. Por ejemplo una matriz B.
	borrarmatriz(B, fb);
	con fb el número de filas de B.
	*/

	for (int i=0; i < f; i++) {
    	delete[] M[i];
    	}
    delete [] M;
}

double** coppy_mat(double **M, int f, int c) {	
  /*Para hacrer una copia de la matriz B en el programa principal.
  	double **Bcopia;
	Bcopia=crearmatriz(Bcopia,fb,cb);
	Bcopia=copiarmatriz(fb,cb);
	con fb el numero de filas de b y cb el numero de columnas de b
  */
  
   double **Mcopia;
   Mcopia=gen_mat(Mcopia,f,c);
	for (int i = 0; i < f; i++){
		for (int j = 0; j < c; j++) {Mcopia[i][j] = M[i][j];}
		}
	return Mcopia;
}


// ========================== Funciones para Diagonalizar ===================================

// Metodo QR con acumulacion de transformacion ortogonal Q_acum:
// Devuelve T (triangular/Schur) y por referencia Q_acum tal que (Q_acum^T) * A * Q_acum � T.
double** qr_triang_q_mat(double **A, int n, double tol, int max_iter, bool usar_hess,
                           double **&Q_acum, int &iter_out) {
    double **T = coppy_mat(A, n, n);
    Q_acum = eye_mat(n);

    if (usar_hess && n > 2) {
        double *v = new double[n];
        for (int k = 0; k < n - 2; k++) {
            double norma = 0.0;
            for (int i = k + 1; i < n; i++) norma += T[i][k] * T[i][k];
            norma = sqrt(norma);
            if (norma == 0.0) continue;

            double alfa = (T[k + 1][k] > 0.0) ? -norma : norma;
            for (int i = 0; i < n; i++) v[i] = 0.0;
            v[k + 1] = T[k + 1][k] - alfa;
            for (int i = k + 2; i < n; i++) v[i] = T[i][k];

            double vv = 0.0;
            for (int i = k + 1; i < n; i++) vv += v[i] * v[i];
            if (vv == 0.0) continue;

            // T = P * T * P (con P simetrica e involutiva: P^T = P, P^2 = I)
            for (int j = 0; j < n; j++) {
                double s = 0.0;
                for (int i = k + 1; i < n; i++) s += v[i] * T[i][j];
                for (int i = k + 1; i < n; i++) T[i][j] -= 2.0 * s * v[i] / vv;
            }
            for (int i = 0; i < n; i++) {
                double s = 0.0;
                for (int j = k + 1; j < n; j++) s += T[i][j] * v[j];
                for (int j = k + 1; j < n; j++) T[i][j] -= 2.0 * s * v[j] / vv;
            }
            for (int i = k + 2; i < n; i++) T[i][k] = 0.0;

            // Q_acum = Q_acum * P  =>  (Q_acum^T) * A * Q_acum se mantiene igual a T
            for (int i = 0; i < n; i++) {
                double s = 0.0;
                for (int j = k + 1; j < n; j++) s += Q_acum[i][j] * v[j];
                for (int j = k + 1; j < n; j++) Q_acum[i][j] -= 2.0 * s * v[j] / vv;
            }
        }
        delete[] v;
    }

    iter_out = 0;
    while (iter_out < max_iter) {
        double bajo = 0.0;
        for (int i = 1; i < n; i++)
            for (int j = 0; j < i; j++) bajo += fabs(T[i][j]);
        if (bajo < tol) break;

        double **Q, **R;
        qr_givens_mat(T, n, Q, R);
        del_mat(T, n);
        T = prod_mat(R, Q, n, n, n, n);

        double **Q_next = prod_mat(Q_acum, Q, n, n, n, n);
        del_mat(Q_acum, n);
        Q_acum = Q_next;

        del_mat(Q, n);
        del_mat(R, n);
        iter_out++;
    }

    if (iter_out >= max_iter) {
        print_warning("qr_triang_q_mat alcanzo max_iter (posibles autovalores complejos o convergencia lenta).");
    }
    return T;
}

// Autovalores (vector evals) y autovectores (matriz evecs de n x n, columna j = autovector de evals[j])
// para una matriz gen�rica A de n x n.
double* qr_eig_vec(double **A, int n, double tol, int max_iter, bool usar_hess,
                   double **&evecs, int &iter_out) {
    double **Q_acum = NULL;
    double **T = qr_triang_q_mat(A, n, tol, max_iter, usar_hess, Q_acum, iter_out);

    double *evals = new double[n];
    for (int i = 0; i < n; i++) evals[i] = T[i][i];

    double **V_T = zeros_mat(n, n);

    // Para cada autovalor lambda = T[k][k], resolvemos (T - lambda*I) * v = 0 por sustitucion regresiva
    for (int k = 0; k < n; k++) {
        double lambda = evals[k];
        double *v = new double[n];
        for (int i = 0; i < n; i++) v[i] = 0.0;

        v[k] = 1.0; // Componente libre para evitar la solucion trivial nula

        // Filas por encima de k: sum_{j=i+1}^{k} (T[i][j] - delta_ij*lambda) * v[j] = -(T[i][k] - delta_ik*lambda)*v[k]
        for (int i = k - 1; i >= 0; i--) {
            double rhs = -T[i][k] * v[k];
            for (int j = i + 1; j < k; j++) {
                rhs -= T[i][j] * v[j];
            }
            double diag = T[i][i] - lambda;
            if (fabs(diag) < 1e-13) {
                // Autovalor repetido o casi degenerado: fijamos v[i] = 1.0 y seguimos hacia arriba
                v[i] = 1.0;
            } else {
                v[i] = rhs / diag;
            }
        }

        // Normalizar v
        double nrm = 0.0;
        for (int i = 0; i < n; i++) nrm += v[i] * v[i];
        nrm = sqrt(nrm);
        if (nrm > 0.0) {
            for (int i = 0; i < n; i++) v[i] /= nrm;
        }

        for (int i = 0; i < n; i++) V_T[i][k] = v[i];
        delete[] v;
    }

    // Transformar autovectores de T a la base original de A: evecs = Q_acum * V_T
    evecs = prod_mat(Q_acum, V_T, n, n, n, n);

    // Normalizar cada columna de evecs
    for (int j = 0; j < n; j++) {
        double nrm = 0.0;
        for (int i = 0; i < n; i++) nrm += evecs[i][j] * evecs[i][j];
        nrm = sqrt(nrm);
        if (nrm > 0.0) {
            for (int i = 0; i < n; i++) evecs[i][j] /= nrm;
        }
    }

    del_mat(V_T, n);
    del_mat(Q_acum, n);
    del_mat(T, n);
    return evals;
}

