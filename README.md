Develop a parallel program to solve the following problems. Please use the "report template" to write your program report.

4.6 - Parallel Hello world.  

4.7 - Simple reduction practice  

4.8 - For all integers less than 1,000,000, the number of times that two consecutive odd integers are both prime.  

4.9 - For all integers less than 1,000,000, the largest gap between a pair of consecutive prime numbers  

4.12 - Pi calculation   

6.8 - Estimate the network latency and bandwidth.  

5.11 - The simplest harmonic progression is $$\frac{1}{1}, \frac{1}{2}, \frac{1}{3}$$
Let $S_n = \sum_{i=1}^n \frac{1}{i}$
a. Write a parallel program that computes these sums to arbitrary precision after the decimal point. For example, S-i = 2.592857142857, to 12 digits of precision after the decimal point. Process 0 should query the user for the two parameters, $n$ and $d$, and broadcast these parameters to the other processes. Processes should work together to compute $S_n$ to $d$ digits of precision after the decimal point. After $S_n$, has been computed, process 0 should print its value. 
b. Benchmark the program computing $S_{1,000,000}$ to 100 digits of precision, using various numbers of processors.  

6.13 - Problem of the game of Life  
<!-- 8.10 - Write a program that implements matrix-vector multiplication based on a checkerboard biock decomposition of the matrix. The program should read the matrix and the vector from an input hie and print the answer to standard output. The names of the hies containing the matrix and the vector should be specihed as command-line arguments.    -->

9.10 - A perfect number is a positive integer whose value is equal to the sum of all its positive factors, excluding itself. The hrst two perfect numbers are 6 and 28; 
$$6=1+2+3$$ 
$$28 = 1+2 + 4 + 7 + 14$$ 
The Greek mathematician Euclid (c. 300 BCE) showed that if $2^n — 1$ is 
prime, then $(2^n - 1)2^{n-1}$ is a perfect number. For example, $2^2 - 1 = 3$ is 
prime, so $(2^2 — 1)2^1 = 6$ is a perfect number. Write a parallel program to find the first eight perfect numbers.  

10.4 - A cylindrical hole with diameter d Is drilled completely through a cube with edge length s so that the center of the ylindrical hole intersects two opposite comers of the cube. Write a program to determine, with five digits of precision, the volume of the portion of the cube that remains when 5 = 2 and d = 0.3. Hint: The distance between the point (xi, yi, zi) and the line x = y = z is 
$$\sin \left[ \cos^{-1} \left( \frac{x_1+y_1+z_1}{\sqrt{3}\sqrt{x_1^2+y_1^2+z_1^2}} \right) \right]\sqrt{x_1^2+y_1^2+z_1^2}.$$  
