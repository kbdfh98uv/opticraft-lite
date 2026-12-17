#pragma once
struct GLFWwindow {int width,height;};
inline void glfwGetFramebufferSize(GLFWwindow* w,int* x,int* y){*x=w->width;*y=w->height;}
