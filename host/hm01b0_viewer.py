import serial
import numpy as np
import cv2
import sys
import time  # Importiamo time per la gestione del tempo

# ==========================================
# CONFIGURAZIONE HARDWARE
# ==========================================
SERIAL_PORT = '/dev/ttyUSB0'
BAUD_RATE = 921600
WIDTH = 96
HEIGHT = 96
FRAME_SIZE = WIDTH * HEIGHT
HEADER = b'\x55\xaa'

def main():
    print(f"Tentativo di connessione a {SERIAL_PORT}...")
    try:
        ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=2.0)
    except Exception as e:
        print(f"ERRORE: Impossibile aprire la porta. {e}")
        sys.exit(1)

    print("Connessione stabilita. Avvio streaming...")
    
    sync_buffer = bytearray()
    frames_received = 0
    
    # Variabili per il calcolo FPS
    start_time = time.time()
    last_fps_time = start_time
    fps = 0

    try:
        while True:
            while len(sync_buffer) < 2:
                byte_in = ser.read(1)
                if not byte_in: continue
                sync_buffer.extend(byte_in)
            
            if bytes(sync_buffer) == HEADER:
                raw_data = ser.read(FRAME_SIZE)
                
                if len(raw_data) == FRAME_SIZE:
                    # Calcolo FPS
                    frames_received += 1
                    current_time = time.time()
                    elapsed = current_time - last_fps_time
                    
                    # Aggiorniamo l'FPS ogni secondo circa
                    if elapsed > 1.0:
                        fps = frames_received / (current_time - start_time)
                        last_fps_time = current_time
                    
                    # Decodifica e visualizzazione
                    image_array = np.frombuffer(raw_data, dtype=np.uint8).reshape((HEIGHT, WIDTH))
                    image_display = cv2.resize(image_array, (WIDTH * 4, HEIGHT * 4), interpolation=cv2.INTER_NEAREST)
                    
                    # Aggiungiamo il testo dell'FPS sull'immagine
                    cv2.putText(image_display, f"FPS: {fps:.2f}", (10, 30), 
                                cv2.FONT_HERSHEY_SIMPLEX, 1, (255, 255, 255), 2)
                    
                    cv2.imshow("HM01B0 Raw Video Stream", image_display)
                    
                    if cv2.waitKey(1) & 0xFF == ord('q'):
                        break
                
                sync_buffer.clear()
            else:
                sync_buffer.pop(0)

    except KeyboardInterrupt:
        print("\nChiusura...")
    finally:
        ser.close()
        cv2.destroyAllWindows()

if __name__ == '__main__':
    main()