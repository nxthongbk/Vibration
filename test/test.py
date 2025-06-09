import numpy as np
import matplotlib.pyplot as plt
import ast
import scipy.signal as signal

freq = 5376.0  # Hz
SENSORS_GRAVITY_EARTH = 9.80665
G_TO_MM_S2 = 9.80665 * 1000  # gia tốc g đổi ra mm/s²
DELTA = 1.0 / freq  # ví dụ: tần số lấy mẫu 2048Hz
NUM_SAMPLE = 2048

with open('.\data_x.txt', 'r') as f:
    content_x = f.read()
dataX = ast.literal_eval(content_x)

with open('.\data_y.txt', 'r') as f:
    content_y = f.read()
dataY = ast.literal_eval(content_y)

with open('.\data_z.txt', 'r') as f:
    content_z = f.read()
dataZ = ast.literal_eval(content_z)

open('log.txt', 'w').close()

class IIR2Filter(object):           
    
    def createCoeffs(self,order,cutoff,filterType,design='butter',rp=1,rs=1,fs=0):
        
        #defining the acceptable inputs for the design and filterType params
        self.designs = ['butter','cheby1','cheby2']
        self.filterTypes1 = ['lowpass','highpass','Lowpass','Highpass','low','high']
        self.filterTypes2 = ['bandstop','bandpass','Bandstop','Bandpass']
        
        #Error handling: other errors can arise too, but those are dealt with 
        #in the signal package.
        self.isThereAnError = 1 #if there was no error then it will be set to 0
        self.COEFFS = [0] #with no error this will hold the coefficients
        
        if design not in self.designs:
            print('Gave wrong filter design! Remember: butter, cheby1, cheby2.')
        elif filterType not in self.filterTypes1 and filterType not in self.filterTypes2:
            print('Gave wrong filter type! Remember: lowpass, highpass', 
                  ', bandpass, bandstop.')
        elif fs < 0:
            print('The sampling frequency has to be positive!')
        else:
            self.isThereAnError = 0
        
        #if fs was given then the given cutoffs need to be normalised to Nyquist
        if fs and self.isThereAnError == 0:
            for i in range(len(cutoff)):
                cutoff[i] = cutoff[i]/fs*2
        
        if design == 'butter' and self.isThereAnError == 0:
            self.COEFFS = signal.butter(order,cutoff,filterType,output='sos')
        elif design == 'cheby1' and self.isThereAnError == 0:
            self.COEFFS = signal.cheby1(order,rp,cutoff,filterType,output='sos')
        elif design == 'cheby2' and self.isThereAnError == 0:
            self.COEFFS = signal.cheby2(order,rs,cutoff,filterType,output='sos')
        
        return self.COEFFS
        
    def __init__(self,order,cutoff,filterType,design='butter',rp=1,rs=1,fs=0):
        self.COEFFS = self.createCoeffs(order,cutoff,filterType,design,rp,rs,fs)
        self.acc_input = np.zeros(len(self.COEFFS))
        self.acc_output = np.zeros(len(self.COEFFS))
        self.buffer1 = np.zeros(len(self.COEFFS))
        self.buffer2 = np.zeros(len(self.COEFFS))
        self.input = 0
        self.output = 0

    def filter(self,input):

        #len(COEFFS[0,:] == 1 means that there was an error in the generation 
        #of the coefficients and the filtering should not be used
        if len(self.COEFFS[0,:]) > 1:
        
            self.input = input
            self.output = 0
            
            #The for loop creates a chain of second order filters according to 
            #the order desired. If a 10th order filter is to be created the 
            #loop will iterate 5 times to create a chain of 5 second order 
            #filters.
            for i in range(len(self.COEFFS)):
                
                
                self.FIRCOEFFS = self.COEFFS[i][0:3]
                self.IIRCOEFFS = self.COEFFS[i][3:6]
                
                #Calculating the accumulated input consisting of the input and 
                #the values coming from the feedbaack loops (delay buffers 
                #weighed by the IIR coefficients).
                self.acc_input[i] = (self.input + self.buffer1[i] 
                * -self.IIRCOEFFS[1] + self.buffer2[i] * -self.IIRCOEFFS[2])
                    
                #Calculating the accumulated output provided by the accumulated
                #input and the values from the delay bufferes weighed by the 
                #FIR coefficients.
                self.acc_output[i] = (self.acc_input[i] * self.FIRCOEFFS[0]
                + self.buffer1[i] * self.FIRCOEFFS[1] + self.buffer2[i] 
                * self.FIRCOEFFS[2])
                
                #Shifting the values on the delay line: acc_input->buffer1->
                #buffer2
                self.buffer2[i] = self.buffer1[i]
                self.buffer1[i] = self.acc_input[i]
                
                self.input = self.acc_output[i]
            
            self.output = self.acc_output[i]
                
        return self.output

class SimpleKalmanFilter:
    def __init__(self, mea_e, est_e, q):
        """
        Khởi tạo Kalman Filter với:
        - mea_e: sai số đo lường (measurement error)
        - est_e: sai số ước lượng ban đầu (estimation error)
        - q: nhiễu quá trình (process noise)
        """
        self._err_measure = mea_e
        self._err_estimate = est_e
        self._q = q

        self._current_estimate = 0.0
        self._last_estimate = 0.0
        self._kalman_gain = 0.0

    def updateEstimate(self, mea):
        """
        Cập nhật ước lượng với giá trị đo mới (mea)
        """
        self._kalman_gain = self._err_estimate / (self._err_estimate + self._err_measure)
        self._current_estimate = self._last_estimate + self._kalman_gain * (mea - self._last_estimate)
        self._err_estimate = (1.0 - self._kalman_gain) * self._err_estimate + \
                             abs(self._last_estimate - self._current_estimate) * self._q
        self._last_estimate = self._current_estimate
        return self._current_estimate

    def setMeasurementError(self, mea_e):
        self._err_measure = mea_e

    def setEstimateError(self, est_e):
        self._err_estimate = est_e

    def setProcessNoise(self, q):
        self._q = q

    def getKalmanGain(self):
        return self._kalman_gain

class MurphyHighPassFilter:
    def __init__(self, cutoff_freq, sample_rate):
        """
        Khởi tạo bộ lọc thông cao Murphy dựa trên tần số cắt và thời gian lấy mẫu.
        """
        self.sample_rate = sample_rate
        self.cutoff_freq = cutoff_freq

        # Khởi tạo trạng thái đầu vào và đầu ra trước đó
        self.x1 = 0.0
        self.x2 = 0.0
        self.y1 = 0.0
        self.y2 = 0.0

        # Tính toán hệ số một lần duy nhất
        self._compute_coefficients()

    def _compute_coefficients(self):
        """
        Tính toán các hệ số của bộ lọc thông cao dựa vào Murphy high-pass filter.
        """
        sampling_time = 1.0 / self.sample_rate
        correction_factor = 1.0

        # Chuyển thông cao thành tương đương thông thấp để sử dụng công thức thiết kế low-pass
        lp_cutoff = 1 / (2 * sampling_time) - self.cutoff_freq
        corrected_cutoff_freq = np.tan(np.pi * lp_cutoff / self.sample_rate) / correction_factor

        K1 = np.sqrt(2) * corrected_cutoff_freq
        K2 = corrected_cutoff_freq ** 2

        a0 = K2 / (1 + K1 + K2)
        a1 = 2 * a0
        a2 = a0

        K3 = a1 / K2

        b1 = -a1 + K3
        b2 = 1 - a1 - K3

        self.c0 = a0
        self.c1 = -a1
        self.c2 = a2
        self.d1 = -b1
        self.d2 = b2

    def process(self, x0):
        """
        Lọc tín hiệu đầu vào x0 và trả về giá trị đã lọc.
        """
        y0 = (self.c0 * x0 +
              self.c1 * self.x1 +
              self.c2 * self.x2 +
              self.d1 * self.y1 +
              self.d2 * self.y2)

        # Cập nhật trạng thái
        self.x2 = self.x1
        self.x1 = x0
        self.y2 = self.y1
        self.y1 = y0

        return y0

def vibration_calculator(rawData):
    acc_sum_sq = 0.0
    a_peak = 0.0
    v_peak = 0.0

    position = 0
    data_len = len(rawData)

    # Tính RMS và Peak gia tốc
    for i in range(0, data_len):
        acc = abs(rawData[i])
        acc_sum_sq += acc * acc
        if acc > a_peak:
            a_peak = acc
            position = i

    a_rms = np.sqrt(acc_sum_sq / data_len)

    # Tính RMS và Peak vận tốc
    v_prev = 0.0
    v_sum_sq = 0.0

    for i in range(1, data_len):
        a1 = rawData[i - 1] * G_TO_MM_S2
        a2 = rawData[i] * G_TO_MM_S2
        v_curr = v_prev + 0.5 * (a1 + a2) * DELTA

        v_sum_sq += v_curr * v_curr

        v_prev = v_curr
        if abs(v_curr) > v_peak:
            v_peak = abs(v_curr)

    v_rms = np.sqrt(v_sum_sq / data_len)

    with open('log.txt', 'a') as f:
        f.write(f"aRMS: {a_rms:.4f}, aPeak: {a_peak:.4f}, vRMS: {v_rms:.4f}, vPeak: {v_peak:.4f}\n")
    
    return rawData[position]


KFfilteredX = []
BWfilteredX = []
iirFilteredX = []
KFfilteredY = []
BWfilteredY = []
iirFilteredY = []
KFfilteredZ = []
BWfilteredZ = []
iirFilteredZ = []

# mea_e(0->1) là tham số điều chỉnh độ "tin tưởng" vào cảm biến:
#     Cao → không tin cảm biến → kết quả mượt nhưng chậm.
#     Thấp → tin cảm biến nhiều → nhanh nhưng dễ nhiễu.
# est_e(0->1) chính là độ tin tưởng vào ước lượng hiện tại:
#     Cao → không tin ước lượng hiện tại lắm, dễ bị thay đổi bởi dữ liệu đo. (>0.3)
#     Thấp → tin tưởng ước lượng hiện tại, ít thay đổi. (<0.2)
# q đại diện cho độ không chắc chắn của mô hình hệ thống
#     Thiết bị đứng yên, giá trị cảm biến ổn định:
#     → q = 0.001 – 0.005 là hợp lý để giữ mượt và ổn định.
#     Thiết bị đang chuyển động, dữ liệu thay đổi nhanh:
#     → q = 0.01 – 0.05 sẽ giúp Kalman theo kịp dữ liệu.

m=0.05
e=0.001
_q=0.15

KFx = SimpleKalmanFilter(mea_e=m, est_e=e, q=_q)
BWx = MurphyHighPassFilter(cutoff_freq=2.0, sample_rate=freq)

KFy = SimpleKalmanFilter(mea_e=m, est_e=e, q=_q)
BWy = MurphyHighPassFilter(cutoff_freq=2.0, sample_rate=freq)

KFz = SimpleKalmanFilter(mea_e=m, est_e=e, q=_q)
BWz = MurphyHighPassFilter(cutoff_freq=2.0, sample_rate=freq)

#####################################################################

# Frequencies are given as Hz, hence they need to be normalised (fs required)
# FilterMains = IIR2Filter(3,[45,55],'bandstop',design='cheby1',rp=0.01,fs=fs)
# Creates a 10th order highpass Butterworth filter with normalised cutoff 
FilterDCx = IIR2Filter(4,0.0003720238095238095,'highpass')
FilterDCy = IIR2Filter(4,0.0003720238095238095,'highpass')
FilterDCz = IIR2Filter(4,0.0003720238095238095,'highpass')

#####################################################################


# Tạo trục thời gian from sample rate
t = np.arange(len(dataX)) / freq  # time = [0, 1/fs, 2/fs, ...]
fig, axs = plt.subplots(9, 1, figsize=(12, 8), sharex=True)

#####################################################################

with open('log.txt', 'a') as f:
    f.write("=================== X ===================\n")
    f.write("Raw data:  ")
aPeak = vibration_calculator(dataX)

for i in dataX:
    iirFilteredX.append(FilterDCx.filter(i))

with open('log.txt', 'a') as f:
    f.write("IIR:       ")
vibration_calculator(iirFilteredX)

for d in dataX:
    BWfilteredX.append(BWx.process(d))

with open('log.txt', 'a') as f:
    f.write("BW:        ")
vibration_calculator(BWfilteredX)
with open('log.txt', 'a') as f:
    f.write(f"A peak = {aPeak:.5f}\n")

axs[0].plot(t, dataX, label='Tín hiệu gốc', color='blue')
axs[0].set_title('Tín hiệu gốc và nhiễu')
axs[0].legend()
axs[0].grid(True)

# Biểu đồ 2: Kalman filter
axs[1].plot(t, iirFilteredX, label='Kalman Filter', color='orange')
axs[1].set_title('Kết quả lọc bằng Kalman Filter')
axs[1].legend()
axs[1].grid(True)

# Biểu đồ 3: High-pass filter
axs[2].plot(t, BWfilteredX, label='High-pass Filter', color='green')
axs[2].set_title('Kết quả lọc bằng High-pass Filter')
axs[2].legend()
axs[2].grid(True)

#####################################################################

with open('log.txt', 'a') as f:
    f.write("\r\n=================== Y ===================\n")
    f.write("Raw data : ")
aPeak = vibration_calculator(dataY)

for i in dataY:
    iirFilteredY.append(FilterDCy.filter(i))

with open('log.txt', 'a') as f:
    f.write("IIR:       ")
vibration_calculator(iirFilteredY)

for d in dataY:
    BWfilteredY.append(BWy.process(d))

with open('log.txt', 'a') as f:
    f.write("BW:        ")
vibration_calculator(BWfilteredY)
with open('log.txt', 'a') as f:
    f.write(f"A peak = {aPeak:.5f}\n")

axs[3].plot(t, dataY, label='Tín hiệu gốc', color='blue')
axs[3].set_title('Tín hiệu gốc và nhiễu')
axs[3].legend()
axs[3].grid(True)

# Biểu đồ 2: Kalman filter
axs[4].plot(t, iirFilteredY, label='Kalman Filter Y', color='orange')
axs[4].set_title('Kết quả lọc bằng Kalman Filter')
axs[4].legend()
axs[4].grid(True)

# Biểu đồ 3: High-pass filter
axs[5].plot(t, BWfilteredY, label='High-pass Filter Y', color='green')
axs[5].set_title('Kết quả lọc bằng High-pass Filter')
axs[5].legend()
axs[5].grid(True)

#####################################################################

with open('log.txt', 'a') as f:
    f.write("\r\n=================== Z ===================\n")
    f.write("Raw data:  ")
aPeak = vibration_calculator(dataZ)

for i in dataZ:
    iirFilteredZ.append(FilterDCz.filter(i))

with open('log.txt', 'a') as f:
    f.write("IIR:       ")
vibration_calculator(iirFilteredZ)

for d in dataZ:
    BWfilteredZ.append(BWz.process(d))

with open('log.txt', 'a') as f:
    f.write("BW:        ")
vibration_calculator(BWfilteredZ)
with open('log.txt', 'a') as f:
    f.write(f"A peak = {aPeak:.5f}\n")

axs[6].plot(t, dataZ, label='Tín hiệu gốc', color='blue')
axs[6].set_title('Tín hiệu gốc và nhiễu')
axs[6].legend()
axs[6].grid(True)

# Biểu đồ 2: Kalman filter
axs[7].plot(t, iirFilteredZ, label='Kalman Filter Z', color='orange')
axs[7].set_title('Kết quả lọc bằng Kalman Filter')
axs[7].legend()
axs[7].grid(True)

# Biểu đồ 3: High-pass filter
axs[8].plot(t, BWfilteredZ, label='High-pass Filter Z', color='green')
axs[8].set_title('Kết quả lọc bằng High-pass Filter')
axs[8].legend()
axs[8].grid(True)

#####################################################################

plt.xlabel('Thời gian (s)')
plt.tight_layout()
plt.show()