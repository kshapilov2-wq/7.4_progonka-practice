// =====================================
// Метод прогонки 
// =====================================

#include <iostream>    
#include <vector>      
#include <cmath>      
#include <iomanip>     
#include <limits>      
#include <algorithm>   

using namespace std;   

// === Вручную задаём константу числа π  ===
const double M_PI = 3.14159265358979323846;

// Структура для подсчёта количества арифметических операций
struct OpCounter {
	long long addsub = 0; 
	long long muls = 0;
	long long divs = 0; 
};

int main() {
	setlocale(LC_ALL, "Russian");

	
	cin.tie(nullptr);            // отвязываем cin от cout

	cout << "Метод прогонки\n";

	// === 1. Ввод параметров ===
	int n;
	cout << "Введите n (число интервалов, N=n+1 узлов) [по умолчанию 100]: ";
	if (!(cin >> n)) { // если пользователь не ввёл число
		cin.clear();
		cin.ignore(numeric_limits<streamsize>::max(), '\n');
		n = 100;
	}
	if (n < 2) { // минимальное число интервалов
		cout << "n слишком мало, устанавливаю n=2.\n";
		n = 2;
	}

	const int N = n + 1; // общее количество узлов
	const double h = 1.0 / n; // шаг 

	// === 2. Выбор режима ===
	cout << "Режим:\n"
		"  1 — тест с точным решением u(x)=sin(pi x), a=b=0, f(x)=(pi^2+1)sin(pi x)\n"
		"  2 — пользовательский: u(0)=a, u(1)=b, f(x)=exp(x)\n"
		"Ваш выбор []: ";
	int mode = 1;
	if (!(cin >> mode)) {
		cin.clear();
		cin.ignore(numeric_limits<streamsize>::max(), '\n');
		mode = 1;
	}

	double a_bc = 0.0, b_bc = 0.0; // граничные условия
	if (mode == 2) {
		cout << "Введите граничные значения a=u(0), b=u(1) [по умолчанию 0 0]: ";
		if (!(cin >> a_bc >> b_bc)) {
			cin.clear();
			cin.ignore(numeric_limits<streamsize>::max(), '\n');
			a_bc = 0.0; b_bc = 0.0;
		}
	}

	// задаём правую часть f(x)
	auto f = [&](double x) {
		if (mode == 1) // тестовый режим
			return (M_PI*M_PI + 1.0) * sin(M_PI * x); // f(x) = (π²+1)sin(πx)
		return exp(x); // пользовательский режим
	};

	// === 3. Формирование трёхдиагональной системы A*x = d ===
	vector<double> a(N, 0.0), b(N, 0.0), c(N, 0.0), d(N, 0.0);

	// первая строка: u(0)=a → 1*u0 = a
	b[0] = 1.0;
	c[0] = 0.0;
	d[0] = (mode == 1 ? 0.0 : a_bc);

	// внутренние узлы: -u_{i-1}/h^2 + (1+2/h^2)u_i - u_{i+1}/h^2 = f(x_i)
	for (int i = 1; i <= N - 2; ++i) {
		a[i] = -1.0 / (h*h);
		b[i] = 1.0 + 2.0 / (h*h);
		c[i] = -1.0 / (h*h);
		double xi = i * h;
		d[i] = f(xi);
	}

	// последняя строка: u(1)=b → 1*uN = b
	a[N - 1] = 0.0;
	b[N - 1] = 1.0;
	c[N - 1] = 0.0;
	d[N - 1] = (mode == 1 ? 0.0 : b_bc);

	// === 4. Проверка диагонального преобладания ===
	bool ok_diag = true, ok_strict = true;
	for (int i = 0; i < N; ++i) {
		double lhs = fabs(b[i]);
		double rhs = fabs(a[i]) + fabs(c[i]);
		if (lhs < rhs) ok_diag = false;
		if (lhs <= fabs(a[i])) ok_strict = false;
	}
	cout << "\nПроверка условий:\n";
	cout << "  |b_k| >= |a_k| + |c_k| : " << (ok_diag ? "выполнено" : "НАРУШЕНО") << "\n";
	cout << "  |b_k| >  |a_k|        : " << (ok_strict ? "выполнено" : "НАРУШЕНО") << "\n";

	// === 5. Метод прогонки ===
	vector<double> alpha(N, 0.0), beta(N, 0.0), gamma(N, 0.0);
	OpCounter ops;

	// --- прямой ход ---
	gamma[0] = b[0];
	alpha[0] = (-c[0]) / gamma[0]; ops.divs++;
	beta[0] = d[0] / gamma[0];    ops.divs++;

	for (int i = 1; i <= N - 2; ++i) {
		gamma[i] = b[i] + a[i] * alpha[i - 1]; ops.muls++; ops.addsub++;
		alpha[i] = (-c[i]) / gamma[i]; ops.divs++;
		beta[i] = (d[i] - a[i] * beta[i - 1]) / gamma[i]; ops.muls++; ops.addsub++; ops.divs++;
	}

	// последний элемент
	gamma[N - 1] = b[N - 1] + a[N - 1] * alpha[N - 2]; ops.muls++; ops.addsub++;
	beta[N - 1] = (d[N - 1] - a[N - 1] * beta[N - 2]) / gamma[N - 1]; ops.muls++; ops.addsub++; ops.divs++;

	// --- обратный ход ---
	vector<double> x(N, 0.0);
	x[N - 1] = beta[N - 1];
	for (int i = N - 2; i >= 0; --i) {
		x[i] = alpha[i] * x[i + 1] + beta[i]; ops.muls++; ops.addsub++;
	}

	// === 6. Проверка точности ===
	auto apply_A = [&](const vector<double>& y) {
		vector<double> Ay(N, 0.0);
		Ay[0] = b[0] * y[0] + c[0] * y[1];
		for (int i = 1; i <= N - 2; ++i)
			Ay[i] = a[i] * y[i - 1] + b[i] * y[i] + c[i] * y[i + 1];
		Ay[N - 1] = a[N - 1] * y[N - 2] + b[N - 1] * y[N - 1];
		return Ay;
	};
	vector<double> Ax = apply_A(x);
	double inf_res = 0.0;
	for (int i = 0; i < N; ++i) inf_res = max(inf_res, fabs(Ax[i] - d[i]));

	double inf_err = 0.0;
	if (mode == 1)
		for (int i = 0; i < N; ++i)
			inf_err = max(inf_err, fabs(x[i] - sin(M_PI * i / n)));

	// === 7. Вывод результатов ===
	cout << "\n=== РЕЗУЛЬТАТ ===\n";
	cout << "Размерность системы: N = " << N << "\n";
	cout << "||A*x - d||_inf = " << inf_res << "\n";
	if (mode == 1) cout << "||x - sin(pi x)||_inf = " << inf_err << "\n";
	cout << "\nКоличество операций:\n";
	cout << "  add/sub = " << ops.addsub << ", muls = " << ops.muls << ", divs = " << ops.divs
		<< ", всего = " << (ops.addsub + ops.muls + ops.divs) << "\n";

	cout << "\nПервые 5 значений решения:\n";
	cout << fixed << setprecision(6);
	for (int i = 0; i < min(N, 5); ++i) {
		double xi = double(i) / n;
		cout << "x(" << xi << ") = " << x[i];
		if (mode == 1) cout << " (точное = " << sin(M_PI * xi) << ")";
		cout << "\n";
	}

	cout << "\nГраницы: u(0)=" << x[0] << ", u(1)=" << x[N - 1] << "\n";
	return 0;
}
