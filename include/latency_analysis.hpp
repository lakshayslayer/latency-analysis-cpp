#ifndef LATENCY_ANALYSIS_HPP
#define LATENCY_ANALYSIS_HPP

#include <chrono>
#include <iostream>
#include <vector>
#include <string>
#include <mutex>
#include <unordered_map>

namespace latency {

    using Clock = std::chrono::steady_clock;

    struct Stats
    {
        long long count = 0;
        double total = 0;
        double min = 1e18;
        double max = 0;

        static const int SAMPLE_SIZE = 10000;
        std::vector<double> samples;

        void add(double x)
        {
            count++;
            total += x;
            min = std::min(min, x);
            max = std::max(max, x);

            if(samples.size() < SAMPLE_SIZE)
            {
                samples.push_back(x);
            }
            else
            {
                long long idx = rand() % count;
                if(idx < SAMPLE_SIZE)
                    samples[idx] = x;
            }
        }

        double percentile(double p)
        {
            if(samples.empty()) return 0;

            int idx = p * samples.size();
            return samples[std::min(idx, (int)samples.size()-1)];
        }
    };

    class Profiler
    {
    private:

        std::unordered_map<std::string, Stats> stats_map;

        std::mutex mtx;

        std::unordered_map<std::string, long long> active;

        Profiler(){}

    public:

        static Profiler& instance()
        {
            static Profiler profiler;
            return profiler;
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
            active[name] = now;
        }

        void end(const std::string& name)
        {
            long long now =
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                Clock::now().time_since_epoch()
            ).count();

            std::lock_guard<std::mutex> lock(mtx);

            auto it = active.find(name);
            if(it == active.end()) return;

            double duration_us = (now - it->second) / 1000.0;

            stats_map[name].add(duration_us);

            active.erase(it);
        }

        void report()
        {
            std::cout << "\n====== LATENCY REPORT ======\n\n";

            for(auto &p : stats_map)
            {
                auto &s = p.second;

                std::sort(s.samples.begin(), s.samples.end());

                std::cout << "Block: " << p.first << "\n";
                std::cout << "Calls: " << s.count << "\n";
                std::cout << "Avg: " << s.total / s.count << " us\n";
                std::cout << "Min: " << s.min << " us\n";
                std::cout << "Max: " << s.max << " us\n";

                std::cout << "P50: " << s.percentile(0.50) << " us\n";
                std::cout << "P90: " << s.percentile(0.90) << " us\n";
                std::cout << "P95: " << s.percentile(0.95) << " us\n";
                std::cout << "P99: " << s.percentile(0.99) << " us\n";

                std::cout << "\n";
            }
        }

        ~Profiler()
        {
            report();
        }
    };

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

}

#define LATENCY_BLOCK(name) latency::ScopeTimer timer_##__LINE__(name)
#define START_TIMER(name) latency::Profiler::instance().start(name)
#define END_TIMER(name) latency::Profiler::instance().end(name)

#endif



