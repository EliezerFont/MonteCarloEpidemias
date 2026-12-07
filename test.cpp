#include <iostream>
#include <omp.h>

using namespace std;

int main() {
    omp_set_num_threads(4);

    #pragma omp parallel
    {
        #pragma omp critical
        {
            cout << "Hola desde el hilo "
                 << omp_get_thread_num()
                 << " de " << omp_get_num_threads()
                 << endl;
        }
    }

    return 0;
}
