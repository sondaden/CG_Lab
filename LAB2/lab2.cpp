#include <GL/glut.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <algorithm>
#include <stack> 
#include <cmath>

using namespace std;

// --- Định nghĩa các hằng số và cấu trúc ---
enum State { CLIPPING_COHEN, CLIPPING_LIANG, FILL_BOUNDARY, FILL_SCANLINE };
State g_state = CLIPPING_COHEN; 

const int X_MIN = 100, Y_MIN = 100;
const int X_MAX = 500, Y_MAX = 400;
const int FILL_RATE = 50; // Số pixel/đường kẻ được tô trong mỗi frame (Tốc độ hoạt hình)

struct Point {
    int x, y;
};

// --- Global Data (Trạng thái) ---
vector<Point> g_points; 
Point g_seed_point = {-1, -1}; 
bool g_is_filled = false;      // TRUE nếu đa giác đã được tô xong
bool g_is_filling = false;     // TRUE nếu đang trong quá trình tô màu (animation)
int g_window_height = 600;

stack<Point> g_fill_stack; 
int g_scan_y_current = 0;
int g_scan_y_max = 0;
int g_scan_y_min = 0;

float g_background_color[3] = {1.0f, 1.0f, 1.0f};

// -------------------------------------------------------------
//                          HÀM TIỆN ÍCH
// -------------------------------------------------------------

void setPixel(int x, int y, float r, float g, float b) {
    glColor3f(r, g, b);
    glBegin(GL_POINTS);
        glVertex2i(x, y);
    glEnd();
}

void getPixel(int x, int y, float color[3]) {
    glFlush(); 
    glReadPixels(x, y, 1, 1, GL_RGB, GL_FLOAT, color);
}

void clearFillArea() {
    // Xóa bộ đệm màu và bộ đệm chiều sâu
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    // Reset các cờ trạng thái
    g_is_filled = false;
    g_is_filling = false;
    while (!g_fill_stack.empty()) g_fill_stack.pop();
    
    glutPostRedisplay();
}

void drawClippingWindow() {
    glColor3f(0.5f, 0.5f, 1.0f);
    glBegin(GL_LINE_LOOP);
        glVertex2i(X_MIN, Y_MIN);
        glVertex2i(X_MAX, Y_MIN);
        glVertex2i(X_MAX, Y_MAX);
        glVertex2i(X_MIN, Y_MAX);
    glEnd();
}

void drawPolygonBoundary(const vector<Point>& points) {
    glColor3f(0.0f, 0.0f, 0.0f);
    glBegin(GL_LINE_LOOP);
    for (const auto& p : points) {
        glVertex2i(p.x, p.y);
    }
    glEnd();
}

void readDataFromFile(const string& filename) {
    ifstream file(filename);
    g_points.clear();
    g_seed_point = {-1, -1};
    g_is_filling = false;
    g_is_filled = false;

    if (!file.is_open()) {
        cerr << "⚠️ LỖI: Khong mo duoc file: " << filename << endl;
        return;
    }

    int x, y;
    while (file >> x >> y) {
        g_points.push_back({x, y});
    }

    file.close();

    if (g_points.empty()) {
        cout << "File rong hoac khong co du lieu toa do hop le." << endl;
    } else {
        cout << "✅ Doc thanh cong " << g_points.size() << " diem tu file: " << filename << endl;
        glutPostRedisplay();
    }
}

// -------------------------------------------------------------
//                          2.1. THUẬT TOÁN XÉN HÌNH
// -------------------------------------------------------------
const int INSIDE = 0, TOP = 8, BOTTOM = 4, RIGHT = 2, LEFT = 1;

int computeOutCode(double x, double y) {
    int code = INSIDE;
    if (x < X_MIN) code |= LEFT; else if (x > X_MAX) code |= RIGHT;
    if (y < Y_MIN) code |= BOTTOM; else if (y > Y_MAX) code |= TOP;
    return code;
}

void cohenSutherlandClip(double x1, double y1, double x2, double y2) {
    int code1 = computeOutCode(x1, y1); int code2 = computeOutCode(x2, y2); bool accept = false;
    while (true) {
        if ((code1 == 0) && (code2 == 0)) { accept = true; break; } else if (code1 & code2) { break; } 
        else {
            double x, y; int outcodeOut = code1 ? code1 : code2;
            if (outcodeOut & TOP) { x = x1 + (x2 - x1) * (Y_MAX - y1) / (y2 - y1); y = Y_MAX; } 
            else if (outcodeOut & BOTTOM) { x = x1 + (x2 - x1) * (Y_MIN - y1) / (y2 - y1); y = Y_MIN; } 
            else if (outcodeOut & RIGHT) { y = y1 + (y2 - y1) * (X_MAX - x1) / (x2 - x1); x = X_MAX; } 
            else if (outcodeOut & LEFT) { y = y1 + (y2 - y1) * (X_MIN - x1) / (x2 - x1); x = X_MIN; } 
            if (outcodeOut == code1) { x1 = x; y1 = y; code1 = computeOutCode(x1, y1); } 
            else { x2 = x; y2 = y; code2 = computeOutCode(x2, y2); }
        }
    }
    if (accept) { glColor3f(0.0f, 0.8f, 0.0f); glBegin(GL_LINES); glVertex2d(x1, y1); glVertex2d(x2, y2); glEnd(); }
}

bool clipTest(double p, double q, double &t1, double &t2) {
    double r;
    if (p < 0.0) { r = q / p; if (r > t2) return false; else if (r > t1) t1 = r; } 
    else if (p > 0.0) { r = q / p; if (r < t1) return false; else if (r < t2) t2 = r; } 
    else if (q < 0.0) { return false; }
    return true; 
}

void liangBarskyClip(double x1, double y1, double x2, double y2) {
    double dx = x2 - x1; double dy = y2 - y1; double t1 = 0.0, t2 = 1.0;
    if (clipTest(-dx, x1 - X_MIN, t1, t2) && clipTest(dx, X_MAX - x1, t1, t2) && 
        clipTest(-dy, y1 - Y_MIN, t1, t2) && clipTest(dy, Y_MAX - y1, t1, t2)) {
        if (t2 < 1.0) { x2 = x1 + t2 * dx; y2 = y1 + t2 * dy; }
        if (t1 > 0.0) { x1 = x1 + t1 * dx; y1 = y1 + t1 * dy; }
        glColor3f(0.0f, 0.8f, 0.0f); glBegin(GL_LINES); glVertex2d(x1, y1); glVertex2d(x2, y2); glEnd();
    }
}

// -------------------------------------------------------------
//                          2.2. THUẬT TOÁN TÔ MÀU (HOẠT HÌNH)
// -------------------------------------------------------------

void boundaryFillStep(float fillColor[3]) {
    int steps = 0;
    float currentColor[3];

    while (!g_fill_stack.empty() && steps < FILL_RATE) {
        Point current = g_fill_stack.top(); g_fill_stack.pop();
        int currX = current.x; int currY = current.y;
        
        if (currX < 0 || currX >= 600 || currY < 0 || currY >= 600) continue; 

        getPixel(currX, currY, currentColor);
        
        // So sánh màu nền (Fill Flood)
        auto is_not_background = [&](float r, float g, float b){ 
            return !(abs(r - g_background_color[0]) < 0.01 && 
                     abs(g - g_background_color[1]) < 0.01 && 
                     abs(b - g_background_color[2]) < 0.01); 
        };

        if (is_not_background(currentColor[0], currentColor[1], currentColor[2])) {
            // Đây là biên (đen) hoặc vùng đã tô. Bỏ qua.
        } else {
            // Đây là màu nền (trắng). Tô màu và đẩy vào stack.
            setPixel(currX, currY, fillColor[0], fillColor[1], fillColor[2]);

            // Thêm 4 pixel lân cận vào stack
            g_fill_stack.push({currX + 1, currY});
            g_fill_stack.push({currX - 1, currY});
            g_fill_stack.push({currX, currY + 1});
            g_fill_stack.push({currX, currY - 1});
        }
        steps++;
    }

    if (g_fill_stack.empty()) {
        g_is_filling = false;
        g_is_filled = true; 
        cout << "Boundary Fill HOAN THANH." << endl;
        glutIdleFunc(NULL); 
    }
}

void scanLineFillStep(const vector<Point>& polygonPoints) {
    float fillR = 0.1f, fillG = 0.5f, fillB = 0.8f; 
    
    for (int k = 0; k < FILL_RATE && g_scan_y_current <= g_scan_y_max; ++k) { 
        int y = g_scan_y_current;
        vector<float> intersections;

        // Tính giao điểm
        for (size_t i = 0; i < polygonPoints.size(); ++i) {
            Point p1 = polygonPoints[i];
            Point p2 = polygonPoints[(i + 1) % polygonPoints.size()];

            if ((p1.y <= y && p2.y > y) || (p2.y <= y && p1.y > y)) {
                if (p1.y == p2.y) continue; 
                double x_intersect = (double)(p2.x - p1.x) * (y - p1.y) / (double)(p2.y - p1.y) + p1.x;
                intersections.push_back(x_intersect);
            }
        }

        sort(intersections.begin(), intersections.end());

        // Tô màu giữa các cặp giao điểm
        glColor3f(fillR, fillG, fillB);
        glBegin(GL_LINES);
        for (size_t i = 0; i + 1 < intersections.size(); i += 2) {
            glVertex2f(intersections[i], y);
            glVertex2f(intersections[i + 1], y);
        }
        glEnd();
        
        g_scan_y_current++;
    }
    
    if (g_scan_y_current > g_scan_y_max) {
        g_is_filling = false;
        g_is_filled = true;
        cout << "Scanline Fill HOAN THANH." << endl;
        glutIdleFunc(NULL); 
    }
}

// -------------------------------------------------------------
//                          CÁC HÀM XỬ LÝ GLUT
// -------------------------------------------------------------

void idle() {
    if (g_is_filling) {
        // Gọi lại hàm vẽ để xử lý bước tô màu tiếp theo
        glutPostRedisplay(); 
    }
}

void renderScene() {
    
    // --- 1. Xóa màn hình ---
    // Không xóa nếu scanline fill đã tô xong
    if (!g_is_filling && !(g_is_filled && g_state == FILL_SCANLINE)) {
        glClear(GL_COLOR_BUFFER_BIT);
        glLoadIdentity();
    }
    
    // --- 2. Xử lý Clipping Modes ---
    if (g_state == CLIPPING_COHEN || g_state == CLIPPING_LIANG) {
        drawClippingWindow();
        if (g_points.size() == 2) {
            Point p1 = g_points[0]; Point p2 = g_points[1];
            
            // In ra thông tin thuật toán
            cout << "\rThuat toan: " << (g_state == CLIPPING_COHEN ? "Cohen-Sutherland" : "Liang-Barsky") << flush;

            // Vẽ đoạn thẳng gốc (Màu đỏ)
            glColor3f(1.0f, 0.0f, 0.0f); glBegin(GL_LINES); glVertex2i(p1.x, p1.y); glVertex2i(p2.x, p2.y); glEnd();
            
            // Vẽ đoạn thẳng đã xén (Màu xanh lá)
            if (g_state == CLIPPING_COHEN) {
                cohenSutherlandClip(p1.x, p1.y, p2.x, p2.y); 
            } else {
                liangBarskyClip(p1.x, p1.y, p2.x, p2.y);
            }
        }
    } 
    
    // --- 3. Xử lý Filling Modes ---
    else if (g_state == FILL_BOUNDARY || g_state == FILL_SCANLINE) {
        if (g_points.size() >= 3) {
            drawPolygonBoundary(g_points);
            
            if (g_is_filling) {
                if (g_state == FILL_BOUNDARY) {
                    float fillColor[] = {0.8f, 0.5f, 0.1f}; 
                    boundaryFillStep(fillColor);
                } else if (g_state == FILL_SCANLINE) {
                    scanLineFillStep(g_points);
                }
                glFlush();
            }
            // Vẽ lại scanline fill nếu đã tô xong
            else if (g_is_filled && g_state == FILL_SCANLINE) {
                float fillR = 0.1f, fillG = 0.5f, fillB = 0.8f;
                for (int y = g_scan_y_min; y <= g_scan_y_max; ++y) {
                    vector<float> intersections;
                    for (size_t i = 0; i < g_points.size(); ++i) {
                        Point p1 = g_points[i];
                        Point p2 = g_points[(i + 1) % g_points.size()];
                        if ((p1.y <= y && p2.y > y) || (p2.y <= y && p1.y > y)) {
                            if (p1.y == p2.y) continue;
                            double x_intersect = (double)(p2.x - p1.x) * (y - p1.y) / (double)(p2.y - p1.y) + p1.x;
                            intersections.push_back(x_intersect);
                        }
                    }
                    sort(intersections.begin(), intersections.end());
                    glColor3f(fillR, fillG, fillB);
                    glBegin(GL_LINES);
                    for (size_t i = 0; i + 1 < intersections.size(); i += 2) {
                        glVertex2f(intersections[i], y);
                        glVertex2f(intersections[i + 1], y);
                    }
                    glEnd();
                }
            }
        }
    }

    glutSwapBuffers(); 
}

void mouse(int button, int state, int x, int y) {
    y = g_window_height - y; 

    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        
        // --- Xử lý Clipping Modes (1, 2) ---
        if (g_state == CLIPPING_COHEN || g_state == CLIPPING_LIANG) {
            if (g_points.size() == 2) {
                // Click thứ 3: Xóa đoạn cũ và bắt đầu đoạn mới
                g_points.clear();
                g_points.push_back({x, y});
                cout << "\nBat dau doan thang moi: (" << x << ", " << y << ")" << endl;
            } else {
                // Click thứ 1 hoặc thứ 2: Định nghĩa đoạn thẳng
                g_points.push_back({x, y});
                cout << "Diem " << g_points.size() << ": (" << x << ", " << y << ")" << endl;
            }
        } 
        
        // --- Xử lý Filling Modes (3, 4) ---
        else if (g_state == FILL_BOUNDARY || g_state == FILL_SCANLINE) {
            if (g_points.empty()) return;
            
            if (g_is_filled) {
                cout << "Hanh dong: Xoa vung to mau." << endl;
                clearFillArea(); 
            } 
            else if (!g_is_filling) {
                g_is_filling = true;
                g_is_filled = false;
                glutIdleFunc(idle); 

                if (g_state == FILL_BOUNDARY) {
                    g_seed_point = {x, y};
                    while (!g_fill_stack.empty()) g_fill_stack.pop();
                    g_fill_stack.push(g_seed_point);
                    cout << "Hanh dong: Bat dau Boundary Fill tu (" << x << ", " << y << ")..." << endl;
                } else if (g_state == FILL_SCANLINE) {
                    g_scan_y_min = g_points[0].y; g_scan_y_max = g_points[0].y;
                    for (const auto& p : g_points) { g_scan_y_min = min(g_scan_y_min, p.y); g_scan_y_max = max(g_scan_y_max, p.y); }
                    g_scan_y_current = g_scan_y_min;
                    cout << "Hanh dong: Bat dau Scanline Fill..." << endl;
                }
            }
        }
        
        glutPostRedisplay();
    }
}

void keyboard(unsigned char key, int x, int y) {
    g_points.clear(); g_seed_point = {-1, -1}; g_is_filled = false; g_is_filling = false;
    while (!g_fill_stack.empty()) g_fill_stack.pop();
    glutIdleFunc(NULL); 
    
    switch (key) {
        case '1': 
            g_state = CLIPPING_COHEN; 
            g_points.clear(); // Clear để chuẩn bị cho 2 lần click
            cout << "Da chuyen sang che do Cohen-Sutherland. Hay click 2 lan de ve doan thang." << endl;
            break;
        case '2': 
            g_state = CLIPPING_LIANG; 
            g_points.clear(); // Clear để chuẩn bị cho 2 lần click
            cout << "Da chuyen sang che do Liang-Barsky. Hay click 2 lan de ve doan thang." << endl;
            break;
        case '3': 
            g_state = FILL_BOUNDARY; 
            g_points.clear(); // Clear trước khi đọc
            readDataFromFile("data.txt"); 
            cout << "Da chuyen sang che do Boundary Fill. Click chuot de bat dau to." << endl;
            break;
        case '4': 
            g_state = FILL_SCANLINE; 
            g_points.clear(); // Clear trước khi đọc
            readDataFromFile("data.txt"); 
            cout << "Da chuyen sang che do Scanline Fill. Click chuot de bat dau to." << endl;
            break;
        case 'c': 
            g_points.clear(); 
            cout << "Xoa du lieu hien tai" << endl; 
            break;
        case 27: 
            exit(0);
        default: 
            return;
    }
    glutPostRedisplay();
}

void init() {
    glClearColor(g_background_color[0], g_background_color[1], g_background_color[2], 1.0f);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    gluOrtho2D(0, 600, 0, 600); glMatrixMode(GL_MODELVIEW);
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    // Khởi tạo mặc định là SINGLE BUFFER cho chế độ tô màu
    glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB); 
    glutInitWindowSize(600, 600);
    glutCreateWindow("LAB 2 - Final Interactive Animation Demo");

    g_window_height = 600;

    init();
    
    glutDisplayFunc(renderScene);
    glutMouseFunc(mouse);
    glutKeyboardFunc(keyboard);

    cout << "--- LAB 2: DEMO TUONG TAC HOAT HINH ---" << endl;
    cout << "1. Cohen-Sutherland | 2. Liang-Barsky | 3. Boundary Fill | 4. Scanline Fill" << endl;
    cout << "----------------------------------------------------------------" << endl;
    
    glutMainLoop();
    return 0;
}