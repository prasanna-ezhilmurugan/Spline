### what is a Spline ?
Spline is a peicewise polynomial function used to construct curves.

instead of finding one enormous curve passing through all the pionts in points.txt file, we create several small polynomial curves and then join them smoothly

in general number of segments = n-1, where n = number of points

Catmull-Rom splines are used in applications such as game camera paths, procedural geomentry and so on...

### Interpolation
estimating unknown value that falls in between 2 or more data points

### tangents 
tangents tells us the direction in which the curve is travelling at a particular point

### Deriving the Catmull–Rom formula

We want a cubic polynomial:

P(t)=at^3+bt^2+ct+d

Here, \(a,b,c,d\) are two-dimensional vector coefficients.

We choose a cubic polynomial because it provides four coefficients, allowing us to satisfy four constraints.
Constraint	Meaning
\(P(0)=P_1\)	Start exactly at the first endpoint
\(P(1)=P_2\)	End exactly at the second endpoint
\(P'(0)=M_1\)	Match the starting tangent
\(P'(1)=M_2\)	Match the ending tangent

Differentiate the cubic polynomial:
\[
P'(t)=3at^2+2bt+c
\]

Substituting the four constraints gives:
\[
\begin{aligned}
d&=P_1\\
c&=M_1\\
a+b+c+d&=P_2\\
3a+2b+c&=M_2
\end{aligned}
\]

Solving these equations gives:
\[
\begin{aligned}
a&=2P_1-2P_2+M_1+M_2\\
b&=-3P_1+3P_2-2M_1-M_2\\
c&=M_1\\
d&=P_1
\end{aligned}
\]

Now substitute the Catmull–Rom tangent definitions:
\[
M_1=\frac{P_2-P_0}{2}
\]

\[
M_2=\frac{P_3-P_1}{2}
\]

After simplification, we arrive at the standard uniform Catmull–Rom formula.
Uniform Catmull–Rom spline equation
\[
\begin{aligned}
P(t)=\frac{1}{2}\big[&2P_1\\
&+(-P_0+P_2)t\\
&+(2P_0-5P_1+4P_2-P_3)t^2\\
&+(-P_0+3P_1-3P_2+P_3)t^3
\big]
\end{aligned}
\]

### Extrapolation 
estimating or predicting a value beyond the range of known data by extending existing trends or pattern

### Procedural Mesh Extrution