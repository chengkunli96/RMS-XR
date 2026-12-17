using System.Collections;
using System.Collections.Generic;
using UnityEngine;

public class DecodeComputeShader : MonoBehaviour
{
    // compute shader
    ComputeShader cs_computeshader;
    int kernal;
    ComputeBuffer cs_point_buffer;
    ComputeBuffer cs_camera_buffer;
    ComputeBuffer cs_vtx_buffer;
    ComputeBuffer cs_col_buffer;
    Vector3[] cs_vertices;
    Color[] cs_colors;

    Vector4 _center;

    struct Camera
    {
        public int imgw;
        public int imgh;
        public float f;
        public float b;
        public float cx;
        public float cy;
        public int minDisp;
        public int maxDisp;
    };

    public void InitialComputeShader(float[] cam_paras)
    {
        cs_computeshader = Resources.Load<ComputeShader>("CSMainx");
        kernal = cs_computeshader.FindKernel("CSMain");

        if (cs_camera_buffer != null)
            cs_camera_buffer.Release();

        if (cs_vtx_buffer != null)
        {
            cs_vtx_buffer.Release();
            cs_vertices = null;

            cs_col_buffer.Release();
            cs_colors = null;
        }

        cs_camera_buffer = new ComputeBuffer(1, 4 * 8);
        Camera[] cs_camera = new Camera[1];
        cs_camera[0].imgw = (int)cam_paras[0];
        cs_camera[0].imgh = (int)cam_paras[1];
        cs_camera[0].f = cam_paras[2];
        cs_camera[0].b = cam_paras[3];
        cs_camera[0].cx = cam_paras[4];
        cs_camera[0].cy = cam_paras[5];
        cs_camera[0].minDisp = (int)cam_paras[6];
        cs_camera[0].maxDisp = (int)cam_paras[7];
        cs_camera_buffer.SetData(cs_camera);
        cs_computeshader.SetBuffer(kernal, "camera_buffer", cs_camera_buffer);

        int pt_num = cs_camera[0].imgw * cs_camera[0].imgh;
        cs_vtx_buffer = new ComputeBuffer(pt_num, 12);
        cs_vertices = new Vector3[pt_num];
        cs_vtx_buffer.SetData(cs_vertices);
        cs_computeshader.SetBuffer(kernal, "output_vtx", cs_vtx_buffer);

        cs_col_buffer = new ComputeBuffer(pt_num, 16);
        cs_colors = new Color[pt_num];
        cs_col_buffer.SetData(cs_colors);
        cs_computeshader.SetBuffer(kernal, "output_col", cs_col_buffer);

        _center = new Vector4(0, 0, 0, 0);
        cs_computeshader.SetVector("center", _center);

        if (cam_paras.Length > 6)
        {
            float mindisp = cam_paras[6];
            cs_computeshader.SetFloat("mindisp", mindisp);
        }
        else
        {
            float mindisp = 5;
            cs_computeshader.SetFloat("mindisp", mindisp);
        }

        Texture2D disp_text = new Texture2D(cs_camera[0].imgw, cs_camera[0].imgh);
        Texture2D col_text = new Texture2D(cs_camera[0].imgw, cs_camera[0].imgh);

        cs_computeshader.SetTexture(kernal, "input_disp", disp_text);
        cs_computeshader.SetTexture(kernal, "input_col", col_text);
    }

    public void ResetCentroid(Vector3 centroid)
    {
        _center = new Vector4(centroid.x, centroid.y, centroid.z, 0);
        cs_computeshader.SetVector("center", _center);
    }

    public void MomentumSetCentroid(Vector3 moment)
    {
        _center = _center + new Vector4(moment.x, moment.y, moment.z, 0);
        cs_computeshader.SetVector("center", _center);
    }

    public void DecodeDispTex(Texture2D disp_text, Texture2D col_text, out Vector3[] out_vet, out Color[] out_col)
    {
        cs_computeshader.SetTexture(kernal, "input_disp", disp_text);
        cs_computeshader.SetTexture(kernal, "input_col", col_text);
        cs_computeshader.Dispatch(kernal, disp_text.width / 8, disp_text.height / 8, 1);
        cs_vtx_buffer.GetData(cs_vertices);
        cs_col_buffer.GetData(cs_colors);

        out_vet = cs_vertices;
        out_col = cs_colors;
    }

    void OnDestroy()
    {
        cs_camera_buffer.Release();
        cs_vtx_buffer.Release();
    }
}
