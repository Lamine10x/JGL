package com.nokia.mid.ui;
import javax.microedition.lcdui.*;
public class DirectUtils { public static DirectGraphics getDirectGraphics(Graphics g) { return new DG(g); } public static Image createImage(int w, int h, int argb) { return Image.jglClear(w, h, argb); } public static Image createImage(byte[] b, int o, int n) { return Image.createImage(b, o, n); } }
