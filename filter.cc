#include <stdlib.h>
// #include <cstdio>
#include <iostream>
#include <chrono>
#include <thread>
#include <mutex>
#include <vector>

void compute_array(int tid, int num, int num_thread, int num_per_thread, float* input_arr, float* output_arr, const float* filter, const int filter_size) {

  int start_idx = tid * num_per_thread;

  if (tid == num_thread - 1) {
    int upper_limit = num - (num_per_thread * (num_thread - 1)) - 2;

    for (int i = 0; i < upper_limit; i++) {
      int idx = start_idx + i;
      for (int j = 0; j < filter_size; j++) {
        output_arr[idx] += input_arr[idx + j] * filter[j];
      }
    }
  } else {
    for (int i = 0; i < num_per_thread; i++) {
      int idx = start_idx + i;
      for (int j = 0; j < filter_size; j++) {
        output_arr[idx] += input_arr[idx + j] * filter[j];
      }
    }
  }
}


int main(int argc, char** argv)
{

  if(argc < 2) std::cout<<"Usage : ./filter num_items"<<std::endl;
  int N = atoi(argv[1]);
  int NT = 32; //Default value. change it as you like.


  //0. Initialize

  const int FILTER_SIZE=3;
  const float k[FILTER_SIZE] = {0.25, 0.5, 0.25};
  float *array_in = new float[N];
  float *array_out_serial = new float[N];
  float *array_out_parallel = new float[N];
  {
    std::chrono::duration<double> diff;
    auto start = std::chrono::steady_clock::now();
    for(int i=0;i<N;i++) {
      array_in[i] = i;
    }
    auto end = std::chrono::steady_clock::now();
    diff = end-start;
    std::cout<<"init took "<<diff.count()<<" sec"<<std::endl;
  }

  {
    //1. Serial
    std::chrono::duration<double> diff;
    auto start = std::chrono::steady_clock::now();
    for(int i=0;i<N-2;i++) {
      for(int j=0;j<FILTER_SIZE;j++) {
        array_out_serial[i] += array_in[i+j] * k[j];
      }
    }
    auto end = std::chrono::steady_clock::now();
    diff = end-start;
    std::cout<<"serial 1D filter took "<<diff.count()<<" sec"<<std::endl;
  }

  {
    //2. parallel 1D filter
    std::chrono::duration<double> diff;
    auto start = std::chrono::steady_clock::now();
    /* TODO: put your own parallelized 1D filter here */
    /****************/
    std::vector<std::thread> threads;
    // std::thread threads[NT];

    if (N < NT) {
      for (int t = 0; t < N; t++) {
        threads.push_back(std::thread(compute_array, t, N, N, 1, array_in, array_out_parallel, k, FILTER_SIZE));
        // threads[t] = std::thread(compute_array, t, N, N, 1, array_in, array_out_parallel, k, FILTER_SIZE);
      }
    } else {
      int element_per_thread = N / NT;
      for (int t = 0; t < NT; t++) {
        threads.push_back(std::thread(compute_array, t, N, NT, element_per_thread, array_in, array_out_parallel, k, FILTER_SIZE));
        // threads[t] = std::thread(compute_array, t, N, NT, element_per_thread, array_in, array_out_parallel, k, FILTER_SIZE);
      }
    }


    for (auto& t: threads) {
      t.join();
    }

    /****************/
    /* TODO: put your own parallelized 1D filter here */
    auto end = std::chrono::steady_clock::now();
    diff = end-start;
    std::cout<<"parallel 1D filter took "<<diff.count()<<" sec"<<std::endl;



    int error_counts=0;
    const float epsilon = 0.01;
    for(int i=0;i<N;i++) {
      float err= std::abs(array_out_serial[i] - array_out_parallel[i]);
      if(err > epsilon) {
        error_counts++;
        if(error_counts < 5) {
          std::cout<<"ERROR at "<<i<<": Serial["<<i<<"] = "<<array_out_serial[i]<<" Parallel["<<i<<"] = "<<array_out_parallel[i]<<std::endl;
          std::cout<<"err: "<<err<<std::endl;
        }
      }
    }


    if(error_counts==0) {
      std::cout<<"PASS"<<std::endl;
    } else {
      std::cout<<"There are "<<error_counts<<" errors"<<std::endl;
    }

  }
  return 0;
}
