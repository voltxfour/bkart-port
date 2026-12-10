package com.ps2port.app;

import android.content.Context;
import java.io.BufferedReader;
import java.io.File;
import java.io.FileReader;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.util.ArrayList;
import java.util.List;

public class ObjPointCloudLoader {
    public static String lastStatus = "INIT";

    public static class PointCloud {
        public final String sourceName;
        public final int totalVertices;
        public final float[] xyz;
        public final float minX, minY, minZ;
        public final float maxX, float maxY, float maxZ;

        public PointCloud(
                String sourceName,
                int totalVertices,
                float[] xyz,
                float minX, float minY, float minZ,
                float maxX, float maxY, float maxZ
        ) {
            this.sourceName = sourceName;
            this.totalVertices = totalVertices;
            this.xyz = xyz;
            this.minX = minX;
            this.minY = minY;
            this.minZ = minZ;
            this.maxX = maxX;
            this.maxY = maxY;
            this.maxZ = maxZ;
        }

        public int getPointCount() {
            return xyz.length / 3;
        }
    }

    public static PointCloud load(Context context, String assetRelPath, int maxPoints) {
        String primaryName = (assetRelPath != null && !assetRelPath.isEmpty())
                ? new File(assetRelPath).getName()
                : "rec14_sub07_t0.obj";

        String[] files = {
            primaryName,
            "rec14_sub07_t0.obj",
            "rec14_sub07_stride144_t0.obj",
            "rec14_sub07_t2.obj",
            "rec14_sub07_stride144_t2.obj",
            "rec13_sub07_world_pts.obj"
        };

        String lastErr = "NONE";

        for (String fname : files) {
            if (fname == null || fname.isEmpty()) continue;
            String[] assetPaths = {
                "bomberman/" + fname,
                fname
            };

            File sdcardFile = new File("/sdcard/Download/bomberman_preview", fname);
            List<Float> raw = new ArrayList<>();
            int totalV = 0;
            String usedSource = null;

            if (sdcardFile.exists() && sdcardFile.isFile()) {
                try {
                    usedSource = sdcardFile.getAbsolutePath();
                    try (BufferedReader br = new BufferedReader(new FileReader(sdcardFile), 8192)) {
                        totalV = parseVertices(br, raw);
                    }
                } catch (IOException ioe) {
                    lastErr = "SD:" + fname + ":" + ioe.getClass().getSimpleName();
                    usedSource = null;
                }
            }

            if ((usedSource == null || raw.isEmpty()) && context != null) {
                for (String ap : assetPaths) {
                    raw.clear();
                    totalV = 0;
                    try (InputStream is = context.getAssets().open(ap);
                         BufferedReader br = new BufferedReader(new InputStreamReader(is), 8192)) {
                        usedSource = "assets/" + ap;
                        totalV = parseVertices(br, raw);
                        if (!raw.isEmpty()) {
                            break;
                        } else {
                            lastErr = "EMPTY:" + ap;
                            usedSource = null;
                        }
                    } catch (IOException ioe) {
                        lastErr = "IO:" + ap + ":" + ioe.getClass().getSimpleName();
                        usedSource = null;
                    }
                }
            }

            if (usedSource == null || raw.isEmpty()) {
                continue;
            }

            int pointCount = raw.size() / 3;
            int step = 1;
            if (maxPoints > 0 && pointCount > maxPoints) {
                step = (int) Math.ceil((double) pointCount / (double) maxPoints);
            }

            List<Float> sampled = new ArrayList<>(Math.min(pointCount, maxPoints > 0 ? maxPoints : pointCount) * 3);
            float minX = Float.POSITIVE_INFINITY, minY = Float.POSITIVE_INFINITY, minZ = Float.POSITIVE_INFINITY;
            float maxX = Float.NEGATIVE_INFINITY, maxY = Float.NEGATIVE_INFINITY, maxZ = Float.NEGATIVE_INFINITY;

            for (int i = 0; i < pointCount; i += step) {
                float x = raw.get(i * 3);
                float y = raw.get(i * 3 + 1);
                float z = raw.get(i * 3 + 2);

                if (Float.isNaN(x) || Float.isNaN(y) || Float.isNaN(z)
                        || Float.isInfinite(x) || Float.isInfinite(y) || Float.isInfinite(z)) {
                    continue;
                }

                sampled.add(x);
                sampled.add(y);
                sampled.add(z);

                if (x < minX) minX = x;
                if (y < minY) minY = y;
                if (z < minZ) minZ = z;
                if (x > maxX) maxX = x;
                if (y > maxY) maxY = y;
                if (z > maxZ) maxZ = z;
            }

            if (sampled.isEmpty()) {
                lastErr = "NAN:" + fname;
                continue;
            }

            float[] arr = new float[sampled.size()];
            for (int i = 0; i < sampled.size(); i++) {
                arr[i] = sampled.get(i);
            }

            lastStatus = "OK:" + fname + "(" + (arr.length / 3) + ")";
            return new PointCloud(usedSource, totalV, arr, minX, minY, minZ, maxX, maxY, maxZ);
        }

        if (context != null) {
            try {
                String[] bList = context.getAssets().list("bomberman");
                String[] rList = context.getAssets().list("");
                int bLen = (bList != null) ? bList.length : -1;
                int rLen = (rList != null) ? rList.length : -1;
                lastStatus = lastErr + " [B:" + bLen + ",R:" + rLen + "]";
                return null;
            } catch (IOException ignored) {
            }
        }

        lastStatus = lastErr;
        return null;
    }

    private static int parseVertices(BufferedReader br, List<Float> out) throws IOException {
        int vCount = 0;
        String line;
        while ((line = br.readLine()) != null) {
            String s = line.trim();
            if (!s.startsWith("v") || s.startsWith("vt") || s.startsWith("vn") || s.startsWith("vp")) {
                continue;
            }
            String rest = s.substring(1).trim();
            String[] parts = rest.split("\\s+");
            if (parts.length >= 3) {
                try {
                    float x = Float.parseFloat(parts[0]);
                    float y = Float.parseFloat(parts[1]);
                    float z = Float.parseFloat(parts[2]);
                    out.add(x);
                    out.add(y);
                    out.add(z);
                    vCount++;
                } catch (NumberFormatException ignored) {
                }
            }
        }
        return vCount;
    }
}
