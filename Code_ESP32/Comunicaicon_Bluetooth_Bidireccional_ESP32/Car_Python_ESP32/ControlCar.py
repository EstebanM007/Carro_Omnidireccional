#!/usr/bin/env python3
"""
=======================================================
CONTROLADOR PYTHON - CARRO OMNIDIRECCIONAL ESP32
Control directo via Serial - Conexión automática
Modo gaming: Control CONTINUO con teclas (MEJORADO)
=======================================================
"""

import tkinter as tk
from tkinter import ttk, scrolledtext, messagebox
import serial.tools.list_ports
import serial
import threading
import time
import sys
import re

class OmniCarController:
    def __init__(self):
        # Inicializar variables primero
        self.serial_connection = None
        self.connected = False
        self.reading_thread = None
        self.stop_reading = False
        self.current_speed = 150
        self.keys_pressed = set()
        self.auto_connecting = False
        
        # Variables para envío continuo
        self.continuous_thread = None
        self.stop_continuous = False
        self.last_command_time = {}
        self.command_interval = 0.1  # Enviar cada 100ms
        
        # Configurar la interfaz después
        self.root = tk.Tk()
        self.setup_ui()
        
        # Configuración de teclas (igual que el ESP32)
        self.key_commands = {
            'w': {'cmd': 'w', 'desc': '🔼 ADELANTE', 'is_movement': True},
            's': {'cmd': 's', 'desc': '🔽 ATRÁS', 'is_movement': True},
            'd': {'cmd': 'd', 'desc': '➡️ DERECHA (LATERAL)', 'is_movement': True},
            'a': {'cmd': 'a', 'desc': '⬅️ IZQUIERDA (LATERAL)', 'is_movement': True},
            'h': {'cmd': 'h', 'desc': '🔄 ROTAR DERECHA', 'is_movement': True},
            'j': {'cmd': 'j', 'desc': '🔄 ROTAR IZQUIERDA', 'is_movement': True},
            'i': {'cmd': 'i', 'desc': '↖️ DIAGONAL ADELANTE-IZQUIERDA', 'is_movement': True},
            'o': {'cmd': 'o', 'desc': '↗️ DIAGONAL ADELANTE-DERECHA', 'is_movement': True},
            'k': {'cmd': 'k', 'desc': '↙️ DIAGONAL ATRÁS-IZQUIERDA', 'is_movement': True},
            'l': {'cmd': 'l', 'desc': '↘️ DIAGONAL ATRÁS-DERECHA', 'is_movement': True},
            'e': {'cmd': 'e', 'desc': '⚡ AUMENTAR VELOCIDAD', 'is_movement': False},
            'q': {'cmd': 'q', 'desc': '🔋 DISMINUIR VELOCIDAD', 'is_movement': False},
            'c': {'cmd': 'c', 'desc': '🚨 LED DERECHO', 'is_movement': False},
            'z': {'cmd': 'z', 'desc': '🚨 LED IZQUIERDO', 'is_movement': False},
            'x': {'cmd': 'x', 'desc': '💡 AMBOS LEDS', 'is_movement': False},
            'space': {'cmd': ' ', 'desc': '⏹️ DETENER', 'is_movement': False}
        }
        
        # Iniciar thread de envío continuo
        self.start_continuous_thread()
        
        # Iniciar búsqueda automática de ESP32
        self.start_auto_connection()
    
    def setup_ui(self):
        """Configurar la interfaz gráfica"""
        self.root.title("🚗 Controlador Carro Omnidireccional ESP32 - MODO CONTINUO")
        self.root.geometry("800x650")
        self.root.configure(bg='#2c3e50')
        
        # Permitir que la ventana capture las teclas
        self.root.focus_set()
        
        # Frame principal
        main_frame = tk.Frame(self.root, bg='#2c3e50')
        main_frame.pack(fill='both', expand=True, padx=10, pady=10)
        
        # Frame superior - Estado
        self.create_status_frame(main_frame)
        
        # Frame de control principal
        self.create_control_frame(main_frame)
        
        # Frame de monitor
        self.create_monitor_frame(main_frame)
        
        # Vincular eventos de teclado
        self.root.bind('<KeyPress>', self.on_key_press)
        self.root.bind('<KeyRelease>', self.on_key_release)
        self.root.focus_force()
        
        # Protocolo de cierre
        self.root.protocol("WM_DELETE_WINDOW", self.on_closing)
    
    def create_status_frame(self, parent):
        """Crear frame de estado superior"""
        status_frame = tk.Frame(parent, bg='#34495e', relief='ridge', bd=2)
        status_frame.pack(fill='x', pady=(0, 10))
        
        # Estado de conexión
        self.status_label = tk.Label(status_frame, text="🔍 BUSCANDO ESP32...", 
                                   font=('Arial', 14, 'bold'), 
                                   bg='#f39c12', fg='white')
        self.status_label.pack(pady=8)
        
        # Puerto actual
        self.port_label = tk.Label(status_frame, text="Puerto: Buscando...", 
                                 font=('Arial', 10), 
                                 bg='#34495e', fg='#ecf0f1')
        self.port_label.pack(pady=(0, 5))
        
        # Frame de velocidad y modo
        info_frame = tk.Frame(status_frame, bg='#34495e')
        info_frame.pack(pady=5)
        
        tk.Label(info_frame, text="⚡ Velocidad:", 
                font=('Arial', 10, 'bold'), bg='#34495e', fg='white').pack(side='left')
        
        self.speed_label = tk.Label(info_frame, text=str(self.current_speed), 
                                  font=('Arial', 10, 'bold'), bg='#f39c12', fg='white',
                                  padx=10)
        self.speed_label.pack(side='left', padx=5)
        
        # Indicador de modo continuo
        tk.Label(info_frame, text="🔄 MODO CONTINUO ACTIVO", 
                font=('Arial', 9, 'bold'), bg='#27ae60', fg='white',
                padx=10).pack(side='left', padx=10)
        
        # Botón de reconexión manual
        self.reconnect_btn = tk.Button(status_frame, text="🔄 RECONECTAR", 
                                     command=self.manual_reconnect,
                                     bg='#3498db', fg='white', 
                                     font=('Arial', 9, 'bold'))
        self.reconnect_btn.pack(pady=5)
    
    def create_control_frame(self, parent):
        """Crear frame de control principal"""
        control_frame = tk.Frame(parent, bg='#2c3e50', relief='ridge', bd=2)
        control_frame.pack(fill='x', pady=(0, 10))
        
        # Título
        tk.Label(control_frame, text="🎮 CONTROLES DE TECLADO - ENVÍO CONTINUO", 
                font=('Arial', 14, 'bold'), bg='#2c3e50', fg='#ecf0f1').pack(pady=8)
        
        # Frame para los botones de control
        buttons_frame = tk.Frame(control_frame, bg='#2c3e50')
        buttons_frame.pack(pady=10)
        
        # Crear grid de botones
        self.create_control_grid(buttons_frame)
        
        # Instrucciones mejoradas
        instructions_frame = tk.Frame(control_frame, bg='#34495e', relief='sunken', bd=1)
        instructions_frame.pack(fill='x', padx=20, pady=10)
        
        instructions_text = """
🎮 INSTRUCCIONES MEJORADAS - MODO CONTINUO:
• Presiona y MANTÉN las teclas de movimiento para movimiento sostenido
• Los comandos se envían automáticamente cada 100ms mientras mantienes la tecla
• El carro se detiene automáticamente al soltar TODAS las teclas de movimiento
• Los comandos de velocidad (Q/E) y LEDs (Z/X/C) se envían una sola vez
• No necesitas hacer clic en ningún lado, solo presiona las teclas
        """
        
        tk.Label(instructions_frame, text=instructions_text.strip(), 
                font=('Arial', 9), bg='#34495e', fg='#ecf0f1', 
                justify='left').pack(pady=8, padx=10)
    
    def create_control_grid(self, parent):
        """Crear grid visual de controles"""
        # Fila 1: Diagonal adelante
        row1 = tk.Frame(parent, bg='#2c3e50')
        row1.pack(pady=2)
        
        self.create_key_button(row1, 'I', '↖️', '#9b59b6')
        self.create_key_button(row1, 'W', '🔼', '#27ae60')
        self.create_key_button(row1, 'O', '↗️', '#9b59b6')
        
        # Fila 2: Laterales y rotación
        row2 = tk.Frame(parent, bg='#2c3e50')
        row2.pack(pady=2)
        
        self.create_key_button(row2, 'A', '⬅️', '#3498db')
        self.create_key_button(row2, 'J', '🔄←', '#e67e22')
        self.create_key_button(row2, 'H', '🔄→', '#e67e22')
        self.create_key_button(row2, 'D', '➡️', '#3498db')
        
        # Fila 3: Diagonal atrás
        row3 = tk.Frame(parent, bg='#2c3e50')
        row3.pack(pady=2)
        
        self.create_key_button(row3, 'K', '↙️', '#9b59b6')
        self.create_key_button(row3, 'S', '🔽', '#e74c3c')
        self.create_key_button(row3, 'L', '↘️', '#9b59b6')
        
        # Fila 4: Velocidad y parada
        row4 = tk.Frame(parent, bg='#2c3e50')
        row4.pack(pady=8)
        
        self.create_key_button(row4, 'Q', '🔋-', '#f39c12')
        self.create_key_button(row4, 'SPACE', '⏹️', '#95a5a6')
        self.create_key_button(row4, 'E', '⚡+', '#f39c12')
        
        # Fila 5: LEDs
        row5 = tk.Frame(parent, bg='#2c3e50')
        row5.pack(pady=2)
        
        self.create_key_button(row5, 'Z', '🚨L', '#f1c40f')
        self.create_key_button(row5, 'X', '💡', '#f1c40f')
        self.create_key_button(row5, 'C', '🚨R', '#f1c40f')
    
    def create_key_button(self, parent, key_text, symbol, color):
        """Crear botón visual para tecla"""
        btn = tk.Button(parent, text=f"{symbol}\n{key_text}", 
                       font=('Arial', 8, 'bold'),
                       bg=color, fg='white', 
                       width=6, height=2,
                       relief='raised', bd=2)
        btn.pack(side='left', padx=3)
        return btn
    
    def create_monitor_frame(self, parent):
        """Crear frame de monitoreo"""
        monitor_frame = tk.Frame(parent, bg='#34495e', relief='ridge', bd=2)
        monitor_frame.pack(fill='both', expand=True)
        
        # Título del monitor
        tk.Label(monitor_frame, text="📊 MONITOR DE COMUNICACIÓN", 
                font=('Arial', 12, 'bold'), bg='#34495e', fg='#ecf0f1').pack(pady=5)
        
        # Console único para todos los mensajes
        self.console = scrolledtext.ScrolledText(monitor_frame, height=12,
                                               bg='#2c3e50', fg='#ecf0f1',
                                               font=('Courier', 9),
                                               insertbackground='#ecf0f1')
        self.console.pack(fill='both', expand=True, padx=5, pady=5)
        
        # Botón para limpiar
        clear_btn = tk.Button(monitor_frame, text="🗑️ Limpiar Monitor", 
                            command=self.clear_console,
                            bg='#95a5a6', fg='white')
        clear_btn.pack(pady=5)
    
    def start_continuous_thread(self):
        """Iniciar thread de envío continuo"""
        self.stop_continuous = False
        self.continuous_thread = threading.Thread(target=self.continuous_sender, daemon=True)
        self.continuous_thread.start()
    
    def continuous_sender(self):
        """Thread que envía comandos continuamente"""
        while not self.stop_continuous:
            current_time = time.time()
            
            # Obtener teclas de movimiento presionadas
            movement_keys = {k for k in self.keys_pressed 
                           if k in self.key_commands and self.key_commands[k]['is_movement']}
            
            if movement_keys and self.connected:
                # Enviar cada comando de movimiento que esté presionado
                for key in movement_keys:
                    # Verificar si ha pasado suficiente tiempo desde el último envío
                    if (key not in self.last_command_time or 
                        current_time - self.last_command_time[key] >= self.command_interval):
                        
                        self.send_command_direct(key, continuous=True)
                        self.last_command_time[key] = current_time
            
            time.sleep(0.05)  # Verificar cada 50ms
    
    def start_auto_connection(self):
        """Iniciar conexión automática en thread separado"""
        if not self.auto_connecting:
            self.auto_connecting = True
            connection_thread = threading.Thread(target=self.auto_connect_loop, daemon=True)
            connection_thread.start()
    
    def auto_connect_loop(self):
        """Bucle de conexión automática"""
        while self.auto_connecting and not self.connected:
            try:
                # Buscar puertos que puedan ser ESP32
                esp32_port = self.find_esp32_port()
                
                if esp32_port:
                    self.log(f"🔍 Intentando conectar a {esp32_port}...")
                    self.connect_to_port(esp32_port)
                else:
                    self.log("🔍 Buscando ESP32... (conecta el cable USB)")
                    time.sleep(2)
                    
            except Exception as e:
                self.log(f"❌ Error en auto-conexión: {str(e)}")
                time.sleep(2)
    
    def find_esp32_port(self):
        """Buscar puerto del ESP32"""
        ports = serial.tools.list_ports.comports()
        
        for port in ports:
            # Buscar descripciones típicas de ESP32
            description = port.description.lower() if port.description else ""
            
            if any(keyword in description for keyword in ['esp32', 'cp210', 'ch340', 'usb-serial', 'silicon labs']):
                return port.device
                
            # También verificar por VID/PID comunes de ESP32
            if hasattr(port, 'vid') and hasattr(port, 'pid'):
                if (port.vid == 0x10C4 and port.pid == 0xEA60) or \
                   (port.vid == 0x1A86 and port.pid == 0x7523):
                    return port.device
        
        # Si no encuentra por descripción, intentar con el primer puerto disponible
        if ports:
            return ports[0].device
            
        return None
    
    def connect_to_port(self, port):
        """Conectar a un puerto específico"""
        try:
            self.serial_connection = serial.Serial(
                port=port,
                baudrate=115200,
                timeout=0.1  # Timeout corto para respuesta rápida
            )
            
            time.sleep(1)  # Esperar inicialización
            
            # Verificar si responde enviando comando de inicialización
            self.serial_connection.write(b'I')
            time.sleep(0.5)
            
            # Leer respuesta para confirmar conexión
            response = ""
            attempts = 0
            while attempts < 5:
                if self.serial_connection.in_waiting > 0:
                    response = self.serial_connection.read_all().decode(errors='ignore')
                    break
                time.sleep(0.2)
                attempts += 1
            
            # Conexión exitosa
            self.connected = True
            self.auto_connecting = False
            
            # Actualizar UI
            self.root.after(0, self.update_connection_status, True, port)
            
            # Iniciar thread de lectura
            self.start_reading_thread()
            
            self.log(f"✅ ¡CONECTADO EXITOSAMENTE a {port}!")
            if response:
                self.log(f"🤖 Respuesta inicial: {response.strip()}")
            
        except Exception as e:
            if self.serial_connection:
                self.serial_connection.close()
            self.serial_connection = None
            raise e
    
    def update_connection_status(self, connected, port=None):
        """Actualizar estado de conexión en UI"""
        if connected:
            self.status_label.config(text="✅ CONECTADO - MODO CONTINUO ACTIVO", bg='#27ae60')
            self.port_label.config(text=f"Puerto: {port}")
        else:
            self.status_label.config(text="🔍 BUSCANDO ESP32...", bg='#f39c12')
            self.port_label.config(text="Puerto: Buscando...")
    
    def start_reading_thread(self):
        """Iniciar thread de lectura"""
        self.stop_reading = False
        self.reading_thread = threading.Thread(target=self.read_responses, daemon=True)
        self.reading_thread.start()
    
    def read_responses(self):
        """Leer respuestas del ESP32"""
        while not self.stop_reading and self.connected:
            try:
                if self.serial_connection and self.serial_connection.in_waiting > 0:
                    response = self.serial_connection.read_all().decode(errors='ignore').strip()
                    if response:
                        self.log(f"🤖 ESP32: {response}")
                        
                        # Actualizar velocidad si viene en la respuesta
                        if "PWM:" in response:
                            try:
                                speed = int(re.findall(r'PWM:(\d+)', response)[0])
                                self.current_speed = speed
                                self.root.after(0, self.update_speed_display)
                            except:
                                pass
                                
            except Exception as e:
                self.log(f"❌ Error leyendo: {str(e)}")
                break
            time.sleep(0.05)
    
    def manual_reconnect(self):
        """Reconexión manual"""
        if self.connected:
            self.disconnect()
        
        self.log("🔄 Iniciando reconexión manual...")
        self.start_auto_connection()
    
    def disconnect(self):
        """Desconectar"""
        self.connected = False
        self.stop_reading = True
        
        if self.reading_thread:
            self.reading_thread.join(timeout=1)
            
        if self.serial_connection:
            self.serial_connection.close()
            self.serial_connection = None
        
        self.update_connection_status(False)
        self.log("❌ Desconectado")
    
    def on_key_press(self, event):
        """Manejar presión de tecla"""
        if not self.connected:
            return
        
        key = event.keysym.lower()
        if key == 'space':
            key = 'space'
        
        # Solo procesar si es una tecla válida
        if key in self.key_commands:
            # Para comandos que no son de movimiento, enviar inmediatamente una vez
            if not self.key_commands[key]['is_movement']:
                if key not in self.keys_pressed:
                    self.keys_pressed.add(key)
                    self.send_command_direct(key, continuous=False)
            else:
                # Para comandos de movimiento, solo agregar a la lista
                # El thread continuo se encargará del envío
                if key not in self.keys_pressed:
                    self.keys_pressed.add(key)
                    self.log(f"🎮 {key.upper()}: {self.key_commands[key]['desc']} - INICIADO")
    
    def on_key_release(self, event):
        """Manejar liberación de tecla"""
        key = event.keysym.lower()
        if key == 'space':
            key = 'space'
        
        if key in self.keys_pressed:
            self.keys_pressed.remove(key)
            
            # Si es una tecla de movimiento, registrar que se detuvo
            if key in self.key_commands and self.key_commands[key]['is_movement']:
                self.log(f"🎮 {key.upper()}: LIBERADO")
                
                # Limpiar tiempo de último comando
                if key in self.last_command_time:
                    del self.last_command_time[key]
        
        # Auto-parada para teclas de movimiento
        movement_keys = {'w', 's', 'a', 'd', 'h', 'j', 'i', 'o', 'k', 'l'}
        if key in movement_keys:
            if not any(k in movement_keys for k in self.keys_pressed):
                self.send_stop_command()
    
    def send_command_direct(self, key, continuous=False):
        """Enviar comando al ESP32 directamente"""
        if not self.connected or not self.serial_connection:
            return
        
        try:
            cmd = self.key_commands[key]['cmd']
            desc = self.key_commands[key]['desc']
            
            # Enviar comando (carácter único como el ESP32 espera)
            self.serial_connection.write(cmd.encode())
            
            # Solo loggear comandos no continuos para evitar spam
            if not continuous:
                self.log(f"📤 {key.upper()}: {desc}")
            
        except Exception as e:
            if not continuous:  # Solo loggear errores de comandos no continuos
                self.log(f"❌ Error enviando: {str(e)}")
    
    def send_stop_command(self):
        """Enviar comando de parada"""
        if self.connected and self.serial_connection:
            try:
                self.serial_connection.write(b' ')
                self.log("📤 STOP: ⏹️ DETENER - Todas las teclas liberadas")
            except:
                pass
    
    def update_speed_display(self):
        """Actualizar display de velocidad"""
        self.speed_label.config(text=str(self.current_speed))
    
    def log(self, message):
        """Agregar mensaje al monitor"""
        timestamp = time.strftime("%H:%M:%S")
        full_message = f"[{timestamp}] {message}\n"
        
        # Usar after para thread safety
        self.root.after(0, self._add_to_console, full_message)
    
    def _add_to_console(self, message):
        """Agregar mensaje a consola (thread-safe)"""
        self.console.insert(tk.END, message)
        self.console.see(tk.END)
        
        # Limitar líneas del console
        lines = int(self.console.index('end-1c').split('.')[0])
        if lines > 100:
            self.console.delete(1.0, f"{lines-50}.0")
    
    def clear_console(self):
        """Limpiar consola"""
        self.console.delete(1.0, tk.END)
        self.log("🗑️ Monitor limpiado")
    
    def on_closing(self):
        """Manejo del cierre de aplicación"""
        # Evitar múltiples llamadas al cierre
        if hasattr(self, '_closing') and self._closing:
            return
        self._closing = True
        
        try:
            # Detener todos los threads
            self.auto_connecting = False
            self.stop_continuous = True
            
            # Esperar que terminen los threads
            if self.continuous_thread and self.continuous_thread.is_alive():
                self.continuous_thread.join(timeout=1)
                
            # Desconectar si está conectado
            if self.connected:
                self.disconnect()
            
            # Destruir la ventana solo si aún existe
            if self.root and self.root.winfo_exists():
                self.root.quit()  # Salir del mainloop
                self.root.destroy()  # Destruir la ventana
                
        except Exception as e:
            print(f"Error durante el cierre: {e}")
        finally:
            # Asegurar que el programa termine
            try:
                if self.root:
                    self.root.quit()
            except:
                pass
    
    def run(self):
        """Ejecutar aplicación"""
        try:
            self.log("🚗 Controlador iniciado - Modo continuo activado")
            self.log("🔄 Comandos de movimiento se envían cada 100ms mientras mantienes la tecla")
            self.root.mainloop()
        except KeyboardInterrupt:
            print("Interrumpido por el usuario")
        except Exception as e:
            print(f"Error en la aplicación: {e}")
        finally:
            # Solo hacer cleanup si no se ha hecho ya
            if not hasattr(self, '_closing') or not self._closing:
                self.cleanup()

    def cleanup(self):
        """Limpieza final de recursos"""
        try:
            # Detener threads
            self.auto_connecting = False
            self.stop_continuous = True
            
            # Desconectar
            if self.connected:
                self.connected = False
                self.stop_reading = True
                
                if self.reading_thread and self.reading_thread.is_alive():
                    self.reading_thread.join(timeout=0.5)
                    
                if self.serial_connection:
                    self.serial_connection.close()
                    self.serial_connection = None
                    
        except Exception as e:
            print(f"Error en cleanup: {e}")

def main():
    """Función principal"""
    print("🚗 Iniciando Controlador de Carro Omnidireccional...")
    print("📡 Conecta tu ESP32 por USB y se conectará automáticamente")
    print("🔄 MODO CONTINUO: Los comandos se envían repetidamente mientras mantienes las teclas")
    
    app = None
    try:
        app = OmniCarController()
        app.run()
    except Exception as e:
        print(f"Error fatal: {e}")
    finally:
        # Cleanup final si la app se creó
        if app and hasattr(app, 'cleanup'):
            app.cleanup()
        print("Aplicación cerrada correctamente")

if __name__ == "__main__":
    main()