import pygame
import socket
import json
import threading

WIDTH, HEIGHT = 800, 600
UDP_IP = "127.0.0.1"
UDP_PORT = 5005

car_dir = 0
car_spd = 0

def udp_listener():
    global car_dir, car_spd
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind((UDP_IP, UDP_PORT))
    
    while True:
        try:
            data, _ = sock.recvfrom(1024)
            payload = json.loads(data.decode())
            car_dir = payload.get("dir", 0)
            car_spd = payload.get("spd", 0)
        except:
            pass

threading.Thread(target=udp_listener, daemon=True).start()

pygame.init()
screen = pygame.display.set_mode((WIDTH, HEIGHT))
pygame.display.set_caption("Xe ảo 2D")
clock = pygame.time.Clock()

car_x, car_y = WIDTH // 2, HEIGHT // 2

running = True
while running:
    for event in pygame.event.get():
        if event.type == pygame.QUIT:
            running = False

    speed_px = (car_spd / 100.0) * 5.0 
    
    if car_dir == 1:
        car_y -= speed_px
    elif car_dir == 2:
        car_y += speed_px
    elif car_dir == 3:
        car_x -= speed_px
        car_y -= speed_px
    elif car_dir == 4:
        car_x += speed_px
        car_y -= speed_px
    elif car_dir == 5:
        car_x -= speed_px
        car_y += speed_px
    elif car_dir == 6:
        car_x += speed_px
        car_y += speed_px

    car_x = max(20, min(WIDTH - 20, car_x))
    car_y = max(20, min(HEIGHT - 20, car_y))

    screen.fill((40, 44, 52)) 
    
    for i in range(0, WIDTH, 40):
        pygame.draw.line(screen, (60, 60, 60), (i, 0), (i, HEIGHT))
    for i in range(0, HEIGHT, 40):
        pygame.draw.line(screen, (60, 60, 60), (0, i), (WIDTH, i))

    car_rect = pygame.Rect(car_x - 15, car_y - 25, 30, 50)
    pygame.draw.rect(screen, (0, 200, 100), car_rect)
    pygame.draw.rect(screen, (255, 255, 0), (car_x - 10, car_y - 25, 20, 5))
    
    font = pygame.font.SysFont("Arial", 24, bold=True)
    dir_name = "STOP"
    if car_dir == 1: dir_name = "FORWARD"
    elif car_dir == 2: dir_name = "BACKWARD"
    elif car_dir == 3: dir_name = "FORWARD_LEFT"
    elif car_dir == 4: dir_name = "FORWARD_RIGHT"
    elif car_dir == 5: dir_name = "BACKWARD_LEFT"
    elif car_dir == 6: dir_name = "BACKWARD_RIGHT"

    text_dir = font.render(f"DIR: {dir_name} ({car_dir})", True, (255, 255, 255))
    text_spd = font.render(f"SPD: {car_spd}%", True, (255, 255, 255))
    
    screen.blit(text_dir, (10, 10))
    screen.blit(text_spd, (10, 40))

    pygame.display.flip()
    clock.tick(60)

pygame.quit()