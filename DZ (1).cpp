#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cmath>
#include <iomanip>
#include <cstdlib>
#include <clocale>

const double PI = 3.14159265358979;
const double g = 9.81;

const double MASS = 155000.0;
const double WING_AREA = 300.0;
const int ENGINES = 4;
const double THRUST_PERCENT = 1.0;

const double H_START = 300.0;
const double V_START = 300.0 / 3.6;
const double H_END = 5000.0;
const double V_END = 750.0 / 3.6;

const int NV = 10;
const int NH = 10;

double interpolate(double x, const std::vector<double>& xs, const std::vector<double>& ys)
{
    if (x <= xs[0])
        return ys[0];
    if (x >= xs[xs.size() - 1])
        return ys[ys.size() - 1];

    for (int i = 0; i < xs.size() - 1; i++)
    {
        if (x >= xs[i] && x <= xs[i + 1])
        {
            double t = (x - xs[i]) / (xs[i + 1] - xs[i]);
            return ys[i] + t * (ys[i + 1] - ys[i]);
        }
    }
    return ys[ys.size() - 1];
}

class TableInterpolator
{
private:
    std::vector<double> altitudes, temperatures, pressures, densities, sound_speeds;

public:
    TableInterpolator()
    {
        altitudes    = { 0, 500, 1000, 2000, 3000, 4000, 5000, 6000, 7000, 8000, 9000, 10000 };
        temperatures = { 288.15, 284.9, 281.651, 275.154, 268.659, 262.166, 255.676,
                         249.187, 242.7, 236.215, 229.733, 223.252 };
        pressures    = { 1.01325e5, 9.54613e4, 8.98763e4, 7.95014e4, 7.01212e4, 6.16604e4,
                         5.40483e4, 4.72176e4, 4.11051e4, 3.56516e4, 3.08007e4, 2.64999e4 };
        densities    = { 1.22500, 1.16727, 1.11166, 1.00655, 0.909254, 0.819347, 0.736429,
                         0.660111, 0.590018, 0.526783, 0.467063, 0.413510 };
        sound_speeds = { 340.294, 338.37, 336.435, 332.532, 328.584, 324.589, 320.545,
                         316.452, 312.306, 308.105, 303.848, 299.532 };
    }

    double getTemperature(double h) { return interpolate(h, altitudes, temperatures); }
    double getPressure(double h) { return interpolate(h, altitudes, pressures); }
    double getDensity(double h) { return interpolate(h, altitudes, densities); }
    double getSoundSpeed(double h) { return interpolate(h, altitudes, sound_speeds); }
    double getMach(double V, double h) { return V / getSoundSpeed(h); }
};

class Aircraft
{
private:
    std::vector<double> polarCy, polarCx;
    std::vector<double> alphaCy, alphaDeg;
    std::vector<double> cyMach, cyDop;
    std::vector<double> thrustH, thrust035, thrust055, thrust080;
    std::vector<double> cpH, cp033, cp055, cp080;
    std::vector<double> zoneH, zoneVmin, zoneVmax;

public:
    double mass;
    double S;
    TableInterpolator env;

    Aircraft()
    {
        mass = MASS;
        S = WING_AREA;

        polarCy = { 0.0, 0.2, 0.4, 0.6, 0.8, 1.0, 1.1, 1.2, 1.26 };
        polarCx = { 0.0215, 0.024, 0.029, 0.037, 0.051, 0.071, 0.084, 0.102, 0.12 };

        alphaCy  = { 0.0, 0.2, 0.4, 0.6, 0.8, 1.0, 1.1, 1.2, 1.3, 1.4 };
        alphaDeg = { 1.6, 3.6, 5.65, 7.9, 10.2, 12.85, 14.1, 15.8, 17.1, 19.5 };

        cyMach = { 0.3, 0.4, 0.5, 0.6, 0.65, 0.7, 0.75, 0.8 };
        cyDop  = { 1.25, 1.207, 1.156, 1.071, 1.02, 0.956, 0.884, 0.78 };

        thrustH   = { 0, 2000, 4000, 6000, 8000 };
        thrust035 = { 7370, 6560, 5780, 5040, 4260 };
        thrust055 = { 6460, 5900, 5350, 4720, 3930 };
        thrust080 = { 5900, 5420, 4940, 4470, 3880 };

        cpH   = { 0, 2000, 4000, 6000, 8000 };
        cp033 = { 0.668, 0.635, 0.609, 0.588, 0.580 };
        cp055 = { 0.765, 0.736, 0.705, 0.674, 0.651 };
        cp080 = { 0.886, 0.854, 0.822, 0.790, 0.744 };

        zoneH    = { 0, 1000, 2000, 3000, 4000, 5000, 6000, 7000, 8000 };
        zoneVmin = { 283, 290, 302, 312, 333, 357, 387, 422, 466 };
        zoneVmax = { 607, 628, 659, 693, 728, 765, 807, 845, 858 };
    }

    double getCyMax(double M)
    {
        return interpolate(M, cyMach, cyDop);
    }

    double getThrust(double H, double M)
    {
        double p1 = interpolate(H, thrustH, thrust035);
        double p2 = interpolate(H, thrustH, thrust055);
        double p3 = interpolate(H, thrustH, thrust080);
        std::vector<double> ms = { 0.35, 0.55, 0.80 };
        std::vector<double> ps = { p1, p2, p3 };
        double oneEngine = interpolate(M, ms, ps) * g;
        return ENGINES * oneEngine * THRUST_PERCENT;
    }

    double getCp(double H, double M)
    {
        double c1 = interpolate(H, cpH, cp033);
        double c2 = interpolate(H, cpH, cp055);
        double c3 = interpolate(H, cpH, cp080);
        std::vector<double> ms = { 0.33, 0.55, 0.80 };
        std::vector<double> cs = { c1, c2, c3 };
        return interpolate(M, ms, cs);
    }

    double getFuelRate(double P, double H, double M)
    {
        return getCp(H, M) * (P / g) / 3600.0;
    }

    double getCx(double Cy)
    {
        return interpolate(Cy, polarCy, polarCx);
    }

    double getAlpha(double Cy)
    {
        return interpolate(Cy, alphaCy, alphaDeg);
    }

    void saveZone(const std::string& filename)
    {
        std::ofstream fout(filename);
        fout << "altitude_m,vmin_kmh,vmax_kmh\n";
        for (int i = 0; i < zoneH.size(); i++)
            fout << zoneH[i] << "," << zoneVmin[i] << "," << zoneVmax[i] << "\n";
        fout.close();
    }

    bool insideZone(double V, double H)
    {
        double Vkmh = V * 3.6;
        return Vkmh >= interpolate(H, zoneH, zoneVmin) - 0.01 && Vkmh <= interpolate(H, zoneH, zoneVmax) + 0.01;
    }
};

struct TrajectoryPoint
{
    double time;
    double L;
    double H;
    double V;
    double theta;
    double alpha;
    double fuel;
    double mass;
};

class Trajectory
{
public:
    std::vector<TrajectoryPoint> points;

    void addPoint(TrajectoryPoint p)
    {
        points.push_back(p);
    }

    double getTotalTime()
    {
        return points[points.size() - 1].time;
    }

    double getTotalFuel()
    {
        return points[points.size() - 1].fuel;
    }

    void print()
    {
        std::cout << " N     t, c    L, км     H, м   V, км/ч  theta, °  alpha, °  топливо, кг\n";
        for (int i = 0; i < points.size(); i++)
        {
            TrajectoryPoint p = points[i];
            std::cout << std::fixed << std::setw(2) << i
                      << std::setprecision(1) << std::setw(9) << p.time
                      << std::setprecision(2) << std::setw(9) << p.L / 1000
                      << std::setprecision(0) << std::setw(9) << p.H
                      << std::setw(10) << p.V * 3.6
                      << std::setprecision(1) << std::setw(10) << p.theta
                      << std::setw(10) << p.alpha
                      << std::setw(13) << p.fuel << "\n";
        }
    }

    void saveToCSV(const std::string& filename)
    {
        std::ofstream fout(filename);
        if (!fout.is_open())
        {
            std::cout << "Ошибка открытия файла " << filename << "\n";
            return;
        }

        fout << "time_s,distance_km,altitude_m,velocity_kmh,theta_deg,alpha_deg,fuel_kg,mass_kg\n";
        for (int i = 0; i < points.size(); i++)
        {
            TrajectoryPoint p = points[i];
            fout << std::fixed << std::setprecision(2) << p.time << "," << p.L / 1000 << "," << p.H << ","
                 << p.V * 3.6 << "," << p.theta << "," << p.alpha << "," << p.fuel << "," << p.mass << "\n";
        }
        fout.close();
    }

    void savePlotScript(const std::string& scriptName, const std::string& csvName, const std::string& pngName,
                        const std::string& zoneName)
    {
        std::ofstream f(scriptName);
        if (!f.is_open())
        {
            std::cout << "Ошибка открытия файла " << scriptName << "\n";
            return;
        }

        f << "set datafile separator ','\n";
        f << "set terminal pngcairo size 1400,1000 font 'Arial,11'\n";
        f << "set output '" << pngName << "'\n";
        f << "set multiplot layout 2,2 title 'Il-76, optimal trajectory'\n";
        f << "set grid\n";

        f << "set title 'H(V)'\n";
        f << "set xlabel 'V, km/h'\n";
        f << "set ylabel 'H, m'\n";
        f << "set key bottom right\n";
        f << "set xrange [200:900]\n";
        f << "set yrange [0:6000]\n";
        f << "plot '" << csvName << "' using 4:3 skip 1 with linespoints lw 2 pt 7 lc 'blue' title 'trajectory', ";
        f << "'" << zoneName << "' using 2:1 skip 1 with lines lw 1 lc 'black' title 'Vmin', ";
        f << "'" << zoneName << "' using 3:1 skip 1 with lines lw 1 lc 'black' dt 2 title 'Vmax'\n";
        f << "set autoscale\n";

        f << "set title 'alpha(L)'\n";
        f << "set xlabel 'L, km'\n";
        f << "set ylabel 'alpha, deg'\n";
        f << "plot '" << csvName << "' using 2:6 skip 1 with fsteps lw 2 lc 'red' notitle\n";

        f << "set title 'H(L)'\n";
        f << "set xlabel 'L, km'\n";
        f << "set ylabel 'H, m'\n";
        f << "plot '" << csvName << "' using 2:3 skip 1 with linespoints lw 2 pt 7 lc 'dark-green' notitle\n";

        f << "set title 'Fuel(L)'\n";
        f << "set xlabel 'L, km'\n";
        f << "set ylabel 'fuel, kg'\n";
        f << "plot '" << csvName << "' using 2:7 skip 1 with linespoints lw 2 pt 7 lc 'dark-violet' notitle\n";

        f << "unset multiplot\n";
        f.close();
    }
};

class DynamicProgrammingSolver
{
private:
    std::string criterion;
    double dV, dH;
    std::vector<std::vector<double>> J;
    std::vector<std::vector<double>> A, B, C;
    std::vector<std::vector<int>> from;
    std::vector<std::vector<TrajectoryPoint>> state;

    double getV(int i) { return V_START + i * dV; }
    double getH(int j) { return H_START + j * dH; }

    bool flySegment(Aircraft& ac, TrajectoryPoint a, double V2, double H2, TrajectoryPoint& b)
    {
        if (!ac.insideZone(V2, H2))
            return false;

        double Vm = (a.V + V2) / 2;
        double Hm = (a.H + H2) / 2;
        double rho = ac.env.getDensity(Hm);
        double M = ac.env.getMach(Vm, Hm);
        double q = rho * Vm * Vm / 2;
        double weight = a.mass * g;
        double P = ac.getThrust(Hm, M);

        double dE = (H2 - a.H) + (V2 * V2 - a.V * a.V) / (2 * g);
        double cosTheta = 1;
        double sinTheta = 0;
        double dt = 0;
        double Cy = 0;

        for (int k = 0; k < 3; k++)
        {
            Cy = weight * cosTheta / (q * ac.S);
            if (Cy > ac.getCyMax(M))
                return false;

            double X = ac.getCx(Cy) * q * ac.S;
            if (P <= X)
                return false;

            dt = weight * dE / ((P - X) * Vm);
            sinTheta = (H2 - a.H) / (Vm * dt);
            if (sinTheta > 1)
                return false;
            cosTheta = sqrt(1 - sinTheta * sinTheta);
        }

        double dFuel = ac.getFuelRate(P, Hm, M) * dt;

        b.time = a.time + dt;
        b.L = a.L + Vm * cosTheta * dt;
        b.H = H2;
        b.V = V2;
        b.theta = asin(sinTheta) * 180 / PI;
        b.alpha = ac.getAlpha(Cy);
        b.fuel = a.fuel + dFuel;
        b.mass = a.mass - dFuel;
        return true;
    }

    double getCost(TrajectoryPoint p)
    {
        if (criterion == "minTime")
            return p.time;
        return p.fuel;
    }

    void tryMove(Aircraft& ac, int i0, int j0, int i, int j, int direction)
    {
        if (i0 < 0 || j0 < 0 || J[i0][j0] >= 1e9)
            return;

        TrajectoryPoint p;
        if (!flySegment(ac, state[i0][j0], getV(i), getH(j), p))
            return;

        double w = getCost(p) - getCost(state[i0][j0]);
        if (direction == 1)
            A[i][j] = w;
        else if (direction == 2)
            B[i][j] = w;
        else
            C[i][j] = w;

        if (getCost(p) < J[i][j])
        {
            J[i][j] = getCost(p);
            state[i][j] = p;
            from[i][j] = direction;
        }
    }

public:
    DynamicProgrammingSolver(std::string criterion)
    {
        this->criterion = criterion;
        dV = (V_END - V_START) / NV;
        dH = (H_END - H_START) / NH;
    }

    Trajectory computeOptimalTrajectory(Aircraft& ac)
    {
        J.assign(NV + 1, std::vector<double>(NH + 1, 1e9));
        A.assign(NV + 1, std::vector<double>(NH + 1, 1e9));
        B.assign(NV + 1, std::vector<double>(NH + 1, 1e9));
        C.assign(NV + 1, std::vector<double>(NH + 1, 1e9));
        from.assign(NV + 1, std::vector<int>(NH + 1, 0));
        state.assign(NV + 1, std::vector<TrajectoryPoint>(NH + 1));

        TrajectoryPoint start;
        start.time = 0;
        start.L = 0;
        start.H = H_START;
        start.V = V_START;
        start.theta = 0;
        start.alpha = ac.getAlpha(MASS * g / (ac.env.getDensity(H_START) * V_START * V_START / 2 * ac.S));
        start.fuel = 0;
        start.mass = MASS;

        state[0][0] = start;
        J[0][0] = 0;

        for (int i = 0; i <= NV; i++)
        {
            for (int j = 0; j <= NH; j++)
            {
                if (i == 0 && j == 0)
                    continue;

                tryMove(ac, i - 1, j, i, j, 1);
                tryMove(ac, i, j - 1, i, j, 2);
                tryMove(ac, i - 1, j - 1, i, j, 3);
            }
        }

        return traceBack();
    }

    Trajectory traceBack()
    {
        Trajectory result;
        if (J[NV][NH] >= 1e9)
        {
            std::cout << "Конечная точка недостижима\n";
            return result;
        }

        std::vector<TrajectoryPoint> path;
        int i = NV;
        int j = NH;
        while (true)
        {
            path.push_back(state[i][j]);
            if (from[i][j] == 0)
                break;
            if (from[i][j] == 1)
                i--;
            else if (from[i][j] == 2)
                j--;
            else
            {
                i--;
                j--;
            }
        }

        for (int k = path.size() - 1; k >= 0; k--)
            result.addPoint(path[k]);
        return result;
    }

    void saveMatrix(std::ofstream& fout, const std::string& title, std::vector<std::vector<double>>& M)
    {
        fout << title << "\n";
        fout << "H \\ V";
        for (int i = 0; i <= NV; i++)
            fout << "\t" << std::fixed << std::setprecision(0) << getV(i) * 3.6;
        fout << "\n";
        for (int j = NH; j >= 0; j--)
        {
            fout << std::setprecision(0) << getH(j);
            for (int i = 0; i <= NV; i++)
            {
                if (M[i][j] >= 1e9)
                    fout << "\t-";
                else
                    fout << "\t" << std::setprecision(1) << M[i][j];
            }
            fout << "\n";
        }
        fout << "\n";
    }

    void saveTables(const std::string& filename)
    {
        std::ofstream fout(filename);
        if (!fout.is_open())
        {
            std::cout << "Ошибка открытия файла " << filename << "\n";
            return;
        }

        fout << "Criterion: " << criterion << "\n";
        fout << "dV = " << dV * 3.6 << " km/h, dH = " << dH << " m\n\n";

        std::string unit = criterion == "minTime" ? "s" : "kg";
        saveMatrix(fout, "Optimal value J (" + unit + ")", J);
        saveMatrix(fout, "Matrix A - acceleration weights (" + unit + ")", A);
        saveMatrix(fout, "Matrix B - climb weights (" + unit + ")", B);
        saveMatrix(fout, "Matrix C - climb+acceleration weights (" + unit + ")", C);

        fout << "Direction (A - acceleration, B - climb, C - climb+acceleration)\n";
        for (int j = NH; j >= 0; j--)
        {
            fout << std::setprecision(0) << getH(j);
            for (int i = 0; i <= NV; i++)
            {
                if (J[i][j] >= 1e9)
                    fout << "\t-";
                else if (from[i][j] == 1)
                    fout << "\tA";
                else if (from[i][j] == 2)
                    fout << "\tB";
                else if (from[i][j] == 3)
                    fout << "\tC";
                else
                    fout << "\tS";
            }
            fout << "\n";
        }
        fout.close();
    }
};

int main()
{
    setlocale(LC_ALL, "Russian");

    Aircraft il76;

    DynamicProgrammingSolver fuelSolver("minFuel");
    Trajectory fuelTrajectory = fuelSolver.computeOptimalTrajectory(il76);
    if (fuelTrajectory.points.size() == 0)
        return 1;

    DynamicProgrammingSolver timeSolver("minTime");
    Trajectory timeTrajectory = timeSolver.computeOptimalTrajectory(il76);
    if (timeTrajectory.points.size() == 0)
        return 1;

    std::cout << "Ил-76, вариант 4: H " << H_START << " -> " << H_END << " м, V "
              << V_START * 3.6 << " -> " << V_END * 3.6 << " км/ч\n\n";

    std::cout << "Критерий: минимум топлива\n";
    fuelTrajectory.print();
    std::cout << "\nКритерий: минимум времени\n";
    timeTrajectory.print();

    std::cout << std::fixed << std::setprecision(1);
    std::cout << "\nИтог:\n";
    std::cout << "min топлива: топливо " << fuelTrajectory.getTotalFuel() << " кг, время "
              << fuelTrajectory.getTotalTime() << " с\n";
    std::cout << "min времени: топливо " << timeTrajectory.getTotalFuel() << " кг, время "
              << timeTrajectory.getTotalTime() << " с\n";

    fuelTrajectory.saveToCSV("il76_min_fuel.csv");
    timeTrajectory.saveToCSV("il76_min_time.csv");
    fuelSolver.saveTables("il76_tables_min_fuel.txt");
    timeSolver.saveTables("il76_tables_min_time.txt");
    il76.saveZone("il76_zone.csv");
    fuelTrajectory.savePlotScript("il76_min_fuel.plt", "il76_min_fuel.csv", "il76_min_fuel.png", "il76_zone.csv");
    timeTrajectory.savePlotScript("il76_min_time.plt", "il76_min_time.csv", "il76_min_time.png", "il76_zone.csv");

    if (std::system("gnuplot il76_min_fuel.plt") == 0 && std::system("gnuplot il76_min_time.plt") == 0)
        std::cout << "Графики: il76_min_fuel.png, il76_min_time.png\n";
    else
        std::cout << "gnuplot не найден, графики можно построить вручную по файлам .plt\n";

    return 0;
}
