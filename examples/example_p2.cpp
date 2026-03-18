#include "../include/latency_analysis_p2.hpp"
#include <vector>
#include <algorithm>

void work1(int i)
{
    LATENCY_BLOCK("sort");

    std::vector<int> v(i);

    std::sort(v.begin(),v.end());
}

void work2()
{
    LATENCY_BLOCK("loop");

    for(int i=0;i<10000000;i++);
}

int main()
{
    latency::Profiler::instance().enable_csv("output/report.csv");
    latency::Profiler::instance().set_sort(
        latency::Profiler::SortBy::P99
    );

    START_TIMER("overall");

    for(int i=1;i<100000;i++)
        work1(i);    

    for(int i=0;i<3;i++)
        work2();

    END_TIMER("overall");

}