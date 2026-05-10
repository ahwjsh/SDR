import numpy as np
import matplotlib.pyplot as plt

# Открываем файл для чтения
name = "rxdata.pcm"

data = []
imag = []
real = []
count = []
counter = 0
with open(name, "rb") as f:
    index = 0
    while (byte := f.read(2)):
        if(index %2 == 0):
            real.append(int.from_bytes(byte, byteorder='little', signed=True))
            counter += 1
            count.append(counter)
        else:
            imag.append(int.from_bytes(byte, byteorder='little', signed=True))
        index += 1

real=np.asarray(real)
imag=np.asarray(imag)

# Инициализируем список для хранения данных

rx_complex = real + imag * 1j
ones=np.ones(10)
rx_conv=np.convolve(rx_complex, ones)
new_array = rx_conv[9::10] # Получаем каждый 10-й элемент, начиная с 10-го
# print(new_array)

p1=0
p2=0
bnts=0.01
nsps = 10
kp = 0.002
zeta = np.sqrt(2) / 2
teta=(bnts/nsps)/(zeta+1/4*zeta)
k1=(-4*zeta*teta)/((1+2*zeta*teta+teta**2)*kp)
k2=(-4*teta**2)/((1+2*zeta*teta+teta**2)*kp)
offset=0
array2=[]
for ns in range(0,len(rx_conv)-nsps,nsps):
    n = offset
    if ns + n + nsps >= len(real):
        break  
    real2 = (real[ns + n] - real[ns + n + nsps]) * real[ns + n + (nsps // 2)]
    imag2 = (imag[ns + n] - imag[ns + n + nsps]) * imag[ns + n + (nsps // 2)]
    error = real2 + imag2
    p1 = error * k1
    p2 = p2 + p1 + error * k2

    p2=p2%1.0
    
    offset = int(round(p2 * nsps))
    # print(offset)
    array2.append(offset)
   
print(array2)

#fig, axs = plt.subplots(2, 1, layout='constrained')
plt.figure(figsize=(10,10))

#axs[1].plot(count, np.abs(data),  color='grey')  # Используем scatter для диаграммы созвездия
plt.subplot(2,1,1)
plt.grid(True)
plt.plot(count,(imag),color='red')  # Используем scatter для диаграммы созвездия
plt.plot(count,(real), color='blue')  # Используем scatter для диаграммы созвездия
# plt.plot(count, rx_complex, color='pink')

plt.subplot(2,1,2)
plt.grid(True)
plt.scatter(np.real(new_array),np.imag(new_array), color='blue')

plt.show()