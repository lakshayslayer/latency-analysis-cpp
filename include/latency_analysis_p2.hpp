#ifndef LATENCY_ANALYSIS_P2_HPP
#define LATENCY_ANALYSIS_P2_HPP

#include <chrono>
#include <iostream>
#include <vector>
#include <string>
#include <mutex>
#include <unordered_map>
#include <algorithm>
#include <fstream>
#include <cstdio>

namespace latency {

using Clock = std::chrono::steady_clock;

// ====================== P2 QUANTILE ======================
class P2Quantile
{
private:
    double p;

    double q[5];
    int n[5];
    double np[5];
    double dn[5];

    int count = 0;

public:
    P2Quantile(double percentile) : p(percentile) {}

    void add(double x)
    {
        if(count < 5)
        {
            q[count++] = x;

            if(count == 5)
            {
                std::sort(q, q + 5);

                for(int i = 0; i < 5; i++)
                    n[i] = i + 1;

                np[0] = 1;
                np[1] = 1 + 2*p;
                np[2] = 1 + 4*p;
                np[3] = 3 + 2*p;
                np[4] = 5;

                dn[0] = 0;
                dn[1] = p / 2;
                dn[2] = p;
                dn[3] = (1 + p) / 2;
                dn[4] = 1;
            }
            return;
        }

        int k;

        if(x < q[0]) { q[0] = x; k = 0; }
        else if(x < q[1]) k = 0;
        else if(x < q[2]) k = 1;
        else if(x < q[3]) k = 2;
        else if(x < q[4]) k = 3;
        else { q[4] = x; k = 3; }

        for(int i = k + 1; i < 5; i++)
            n[i]++;

        for(int i = 0; i < 5; i++)
            np[i] += dn[i];

        for(int i = 1; i <= 3; i++)
        {
            double d = np[i] - n[i];

            if( (d >= 1 && n[i+1] - n[i] > 1) ||
                (d <= -1 && n[i-1] - n[i] < -1) )
            {
                int sign = (d >= 0) ? 1 : -1;

                double q_new =
                q[i] + sign * (
                    (n[i] - n[i-1] + sign) * (q[i+1] - q[i]) / (n[i+1] - n[i])
                  + (n[i+1] - n[i] - sign) * (q[i] - q[i-1]) / (n[i] - n[i-1])
                ) / (n[i+1] - n[i-1]);

                if(q_new > q[i-1] && q_new < q[i+1])
                    q[i] = q_new;
                else
                    q[i] = q[i] + sign * (q[i + sign] - q[i]) /
                                      (n[i + sign] - n[i]);

                n[i] += sign;
            }
        }

        count++;
    }

    double get() const
    {
        if(count == 0) return 0;

        if(count < 5)
        {
            std::vector<double> temp(q, q + count);
            std::sort(temp.begin(), temp.end());

            int idx = std::min((int)(p * temp.size()), (int)temp.size() - 1);
            return temp[idx];
        }

        return q[2];
    }
};

// ====================== STATS ======================
struct Stats
{
    long long count = 0;
    double total = 0;
    double min = 1e18;
    double max = 0;

    P2Quantile p50{0.5};
    P2Quantile p90{0.9};
    P2Quantile p95{0.95};
    P2Quantile p99{0.99};

    void add(double x)
    {
        count++;
        total += x;
        min = std::min(min, x);
        max = std::max(max, x);

        p50.add(x);
        p90.add(x);
        p95.add(x);
        p99.add(x);
    }

    double avg() const
    {
        return count ? total / count : 0;
    }
};

// ====================== PROFILER ======================
class Profiler
{
public:
    enum class SortBy {
        TOTAL,
        AVG,
        MAX,
        P99
    };

private:
    std::unordered_map<std::string, Stats> stats_map;
    std::unordered_map<std::string, std::vector<long long>> active;

    std::mutex mtx;

    bool export_csv = false;
    std::string csv_file = "latency_report.csv";
    SortBy sort_by = SortBy::TOTAL;

    Profiler(){}

public:
    static Profiler& instance()
    {
        static Profiler p;
        return p;
    }

    void enable_csv(const std::string& filename = "latency_report.csv")
    {
        export_csv = true;
        csv_file = filename;
    }

    void set_sort(SortBy s)
    {
        sort_by = s;
    }

    void record(const std::string& name, double duration_us)
    {
        std::lock_guard<std::mutex> lock(mtx);
        stats_map[name].add(duration_us);
    }

    void start(const std::string& name)
    {
        long long now =
        std::chrono::duration_cast<std::chrono::nanoseconds>(
            Clock::now().time_since_epoch()
        ).count();

        std::lock_guard<std::mutex> lock(mtx);
        active[name].push_back(now);
    }

    void end(const std::string& name)
    {
        long long now =
        std::chrono::duration_cast<std::chrono::nanoseconds>(
            Clock::now().time_since_epoch()
        ).count();

        std::lock_guard<std::mutex> lock(mtx);

        auto &vec = active[name];
        if(vec.empty()) return;

        long long start_time = vec.back();
        vec.pop_back();

        double duration_us = (now - start_time) / 1000.0;

        stats_map[name].add(duration_us);
    }

    void report()
    {
        std::vector<std::pair<std::string, Stats>> entries(stats_map.begin(), stats_map.end());

        std::sort(entries.begin(), entries.end(),
        [&](auto &a, auto &b)
        {
            const Stats &A = a.second;
            const Stats &B = b.second;

            switch(sort_by)
            {
                case SortBy::TOTAL: return A.total > B.total;
                case SortBy::AVG:   return A.avg() > B.avg();
                case SortBy::MAX:   return A.max > B.max;
                case SortBy::P99:   return A.p99.get() > B.p99.get();
            }
            return false;
        });

        std::cout << "\n========== LATENCY REPORT ==========\n\n";

        printf("%-20s %-10s %-12s %-12s %-12s %-12s\n",
               "BLOCK", "CALLS", "AVG(us)", "P99(us)", "MAX(us)", "TOTAL(us)");

        std::cout << "--------------------------------------------------------------------------\n";

        for(auto &p : entries)
        {
            auto &name = p.first;
            auto &s = p.second;

            printf("%-20s %-10lld %-12.2f %-12.2f %-12.2f %-12.2f\n",
                   name.c_str(),
                   s.count,
                   s.avg(),
                   s.p99.get(),
                   s.max,
                   s.total);
        }

        std::cout << "\n";

        if(export_csv)
        {
            std::ofstream file(csv_file);

            file << "BLOCK,CALLS,AVG_US,P50_US,P90_US,P95_US,P99_US,MIN_US,MAX_US,TOTAL_US\n";

            for(auto &p : entries)
            {
                auto &name = p.first;
                auto &s = p.second;

                file << name << ","
                     << s.count << ","
                     << s.avg() << ","
                     << s.p50.get() << ","
                     << s.p90.get() << ","
                     << s.p95.get() << ","
                     << s.p99.get() << ","
                     << s.min << ","
                     << s.max << ","
                     << s.total << "\n";
            }

            file.close();
            std::cout << "CSV exported to: " << csv_file << "\n";
        }
    }

    ~Profiler()
    {
        report();
    }
};

// ====================== RAII TIMER ======================
class ScopeTimer
{
private:
    std::string name;
    Clock::time_point start;

public:
    ScopeTimer(const std::string& n)
        : name(n), start(Clock::now()) {}

    ~ScopeTimer()
    {
        auto end = Clock::now();

        double duration_us =
        std::chrono::duration<double, std::micro>(end - start).count();

        Profiler::instance().record(name, duration_us);
    }
};

} // namespace latency

// ====================== MACROS ======================
#define LATENCY_BLOCK(name) latency::ScopeTimer timer_##__LINE__(name)
#define START_TIMER(name) latency::Profiler::instance().start(name)
#define END_TIMER(name) latency::Profiler::instance().end(name)

#endif