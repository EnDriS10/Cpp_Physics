#include <iostream>
#include <cmath>
#include <iomanip>
#include <fstream>

using namespace std;

const double NAN_ = sqrt(-1.0);

void print_error(const char* mensaje, const char* detalle = NULL);
void print_error_int(const char* mensaje, int valor);
void print_warning(const char* mensaje, const char* detalle = NULL);
double* zeros_vect(int n);

int count_lines_file(const char* filename);
void read_xy_file(const char* filename, double *x, double *y, int m);

double simpson13_vect(double *x, double *y, int n_puntos);
double trapecio_comp_vect(double *x, double *y, int n_puntos);


//Datos
double S_Al = 0.193; double S_O=0.711; double S_C=0.296;

int main() {
	int N_O = count_lines_file("O1s.dat"); int N_Al = count_lines_file("Al2p.dat") ; int N_C = count_lines_file("C1s.dat");
	double* x_O= zeros_vect(N_O); double* x_Al= zeros_vect(N_Al); double* x_C= zeros_vect(N_C);
	double* y_O= zeros_vect(N_O); double* y_Al= zeros_vect(N_Al); double* y_C= zeros_vect(N_C);

	
	read_xy_file("O1s.dat", x_O, y_O, N_O);		read_xy_file("Al2p.dat", x_Al, y_Al, N_Al);		read_xy_file("C1s.dat", x_C, y_C, N_C);
	
	double I_O= simpson13_vect(x_O,y_O,N_O); double I_Al= simpson13_vect(x_Al,y_Al,N_Al); double I_C= simpson13_vect(x_C,y_C,N_C);
	
	double I_O_trapecio= trapecio_comp_vect(x_O,y_O,N_O); 
	double I_Al_trapecio= trapecio_comp_vect(x_Al,y_Al,N_Al); 
	double I_C_trapecio= trapecio_comp_vect(x_C,y_C,N_C);
	
	cout<<" (a-1) Las Intensidades de O, Al, y C respectivamente (usando la regla del Trapecio) son "<<I_O_trapecio <<" , "<<I_Al_trapecio <<" ,y "<<I_C_trapecio<<endl;
	cout<<" (a-2) Las Intensidades de O, Al, y C respectivamente (usando la regla de Simpson) son "<<I_O <<" , "<<I_Al <<" ,y "<<I_C<<endl;
	cout<<endl;
	
	double k_O = I_O/S_O; double k_Al= I_Al/S_Al; double k_C = I_C/S_C; double kT = k_O + k_Al + k_C;
	double C_O = k_O/kT; double C_Al = k_Al/kT; double C_C = k_C/kT;
	
	cout<<" (b) Las 'concentraciones' de O, Al, y C respectivamente son "<<C_O <<" , "<<C_Al <<" ,y "<<C_C<<endl;
	cout<<" (Al_"<<C_Al<<")(O_"<<C_O<<"). Por tanto "<<"AlO_"<<C_O/C_Al<<" Que es aproximadamente Al2O3"<<endl;
	
	delete[] x_O; delete[] x_Al; delete[] x_C;
	delete[] y_O; delete[] y_Al; delete[] y_C;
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
    cout << "[MATCLUB AVISO]: " << mensaje;
    if (detalle != NULL) cout << " (" << detalle << ")";
    cout << endl;
}

double* zeros_vect(int n) { 
  	double *c ;        c = new double [n]();
return c; 
}

// ========================== Archivos =====================================
int count_lines_file(const char* filename) {
    ifstream fentrada(filename, ios::in);
    if (!fentrada) {
        print_error("No se pudo abrir el archivo", filename);
        return -1;
    }
    
    int m = 0;
    double x, y;
    while (fentrada >> x >> y) {
        m++;
    }
    fentrada.close();
    return m;
}

void read_xy_file(const char* filename, double *x, double *y, int m) {
    ifstream fentrada(filename, ios::in);
    if (!fentrada) {
        print_error("No se pudo abrir el archivo para lectura", filename);
        return;
    }
    
    for (int i = 0; i < m; i++) {
        fentrada >> x[i] >> y[i];
    }
    fentrada.close();
}

// ========================== Integral ====================================
double simpson13_vect(double *x, double *y, int n_puntos) {

    if (n_puntos < 2) { print_error_int("simpson13_comp_vect: se necesitan al menos 2 puntos", n_puntos); return NAN_; }
    int m = n_puntos - 1;                 // numero de subintervalos
    double h = (x[m] - x[0]) / m;         // paso calculado automaticamente desde x

    for (int i = 0; i < m; i++) {
        if (fabs((x[i + 1] - x[i]) - h) > 1e-6 * fabs(h)) {
            print_warning("simpson13_comp_vect: los puntos x no son equiespaciados.");
            break;
        }
    }

    int ms = m - (m % 2);                 // subintervalos tratados con Simpson
    double res = 0.0;
    if (ms > 0) {
        double suma = y[0] + y[ms];
        for (int i = 1; i < ms; i++) suma += ((i % 2 == 0) ? 2.0 : 4.0) * y[i];
        res = h / 3.0 * suma;
    }
    if (m % 2 == 1) res += (x[m] - x[m - 1]) * (y[m - 1] + y[m]) / 2.0;
    return res;
}


double trapecio_comp_vect(double *x, double *y, int n_puntos) {

    if (n_puntos < 2) { print_error_int("trapecio_comp_vect: se necesitan al menos 2 puntos", n_puntos); return NAN_; }
    int m = n_puntos - 1;                 // numero de subintervalos
    double h = (x[m] - x[0]) / m;         // paso calculado automaticamente desde x

    for (int i = 0; i < m; i++) {
        if (fabs((x[i + 1] - x[i]) - h) > 1e-6 * fabs(h)) {
            print_warning("trapecio_comp_vect: los puntos x no son equiespaciados.");
            break;
        }
    }

    double suma = 0.5 * (y[0] + y[m]);
    for (int i = 1; i < m; i++) suma += y[i];
    return h * suma;
}
