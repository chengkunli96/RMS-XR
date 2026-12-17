using UnityEngine;
using System.Collections.Generic;
using System;
using System.Collections;
using UnityEngine.UI;
using UnityEngine.Events;
using System.Threading;

using Microsoft.MixedReality.Toolkit.Input;
using Microsoft.MixedReality.Toolkit.Utilities;
using Microsoft.MixedReality.Toolkit.UI;
using Microsoft.MixedReality.Toolkit.UI.BoundsControl;


public class PointCloudRenderer : MonoBehaviour
{
    public float pointSize = 0.0005f;  // shader's point size
    public GameObject frameSlate;  // the slate to show the received video
    //public GameObject pointCloudElem; // prefab shader
    public ElemRenderer renderer;
    public GameObject pointCloudBounds;
    public GameObject stereoCamera;

    BoundsController pointCloudBoundsController;
    float prePointSize;
    Vector3 prePointCloudPosShift;
    float prePointCloudScale;
    float[] camera_parameters;
    int pointCloudVertexNum;

    Renderer frameSlateRenderer;
    // compute shader
    DecodeComputeShader disp_decoder;
    // buffer to store the received data
    Texture2D texDisparity;
    Texture2D texRGB;

    bool first_computed;

    private void Awake()
    {
        frameSlateRenderer = frameSlate.transform.Find("ContentQuad").GetComponent<Renderer>();
        pointCloudBoundsController = pointCloudBounds.GetComponent<BoundsController>();
        prePointSize = pointSize;
        prePointCloudPosShift = new Vector3(0, 0, 0);
        prePointCloudScale = transform.localScale.x;
        pointCloudVertexNum = 0;
        first_computed = false;
    }

    void Start()
    {
        disp_decoder = new DecodeComputeShader();
    }

    void Update()
    {
        UpdatePointSize();
        UpdatePointCloudTransform();
        UpdatePointCloudScale();
    }

    public void UpdatePointSize()
    {
        if (Mathf.Abs(pointSize - prePointSize) > 1e-6 || transform.hasChanged)
        {
            if (renderer != null)
            {
                float _pointSize = pointSize * transform.localScale.x;
                renderer.UpdatePointSize(_pointSize);
            }
            prePointSize = pointSize;
        }
    }

    public void SetPixelSize(PinchSlider pixelProxy)
    {
        pointSize = pixelProxy.SliderValue / 1000.0f;
    }

    public void UpdatePointCloudTransform()
    {
        if (pointCloudBoundsController.IsAvailable())
        {
            Vector3 pos = pointCloudBoundsController.GetPosition();
            Vector3 angles = pointCloudBoundsController.GetRotation();

            if (pointCloudBoundsController.transform.hasChanged)
            {
                transform.localPosition = pos;
                transform.localEulerAngles = angles;
            }
        }
    }

    public void UpdatePointCloudScale()
    {
        if (pointCloudBoundsController.IsAvailable())
        {
            float scale = pointCloudBoundsController.GetScale();
            if (Mathf.Abs(scale - prePointCloudScale) > 1e-6)
            {
                transform.localScale = new Vector3(scale * prePointCloudScale,
                    scale * prePointCloudScale, scale * prePointCloudScale);
            }
        }
        else
        {
            prePointCloudScale = transform.localScale.x;
        }
    }

    public void InitialPointCloud(float[] cam_paras)
    {
        if (cam_paras.Length < 6)
            throw new Exception("camera parameters' len must >= 6.");
        camera_parameters = new float[cam_paras.Length];
        cam_paras.CopyTo(camera_parameters, 0);

        // initial mesh and compute shader
        pointCloudVertexNum = (int)(camera_parameters[0]) * (int)(camera_parameters[1]);
        disp_decoder.InitialComputeShader(camera_parameters);
        renderer.InitialMesh((int)camera_parameters[0], (int)camera_parameters[1]);

        // initial decoder data buffer
        if (texDisparity != null)
        {
            Destroy(texDisparity);
            Destroy(texRGB);
            texDisparity = null;
            texRGB = null;
        }
        texDisparity = new Texture2D((int)camera_parameters[0], (int)camera_parameters[1]);
        texRGB = new Texture2D((int)camera_parameters[0], (int)camera_parameters[1]);

        transform.localPosition = new Vector3(0.0f, 0.0f, 0.0f);
        transform.localRotation = Quaternion.identity;
        transform.localScale = new Vector3(1.0f, 1.0f, 1.0f);
        first_computed = false;
    }

    void GetMinMaxVtx(Vector3[] points, out Vector3 minVec, out Vector3 maxVec)
    {
        minVec = new Vector3(0, 0, 0);
        maxVec = new Vector3(0, 0, 0);

        for (int m = 0; m < points.Length; m++)
        {
            Vector3 tmpVec = points[m];
            if (m == 0)
            {
                minVec = tmpVec;
                maxVec = tmpVec;
            }
            else
            {
                for (int j = 0; j < 3; j++)
                {
                    if (tmpVec[j] < minVec[j])
                        minVec[j] = tmpVec[j];
                    if (tmpVec[j] > maxVec[j])
                        maxVec[j] = tmpVec[j];
                }
            }
        }
    }

    public void UpdatePointCLoud(byte[] arrDisparitiesBuff, byte[] arrColorsBuff)
    {
        texDisparity.LoadImage(arrDisparitiesBuff);
        texRGB.LoadImage(arrColorsBuff);

        // Debug.Log(texDisparity.GetPixel(100, 100));

        // load to video frame window
        if (frameSlate.activeSelf)
        {
            // frameSlateRenderer.material.mainTexture = texDisparity;
            frameSlateRenderer.material.mainTexture = texRGB;
        }

        if (!first_computed)
        {
            Vector3[] vertices_tmp;
            Color[] colors_tmp;
            disp_decoder.ResetCentroid(new Vector3(0, 0, 0));
            disp_decoder.DecodeDispTex(texDisparity, texRGB, out vertices_tmp, out colors_tmp);

            Vector3 minVec, maxVec;
            GetMinMaxVtx(vertices_tmp, out minVec, out maxVec);
            Vector3 center = (minVec + maxVec) / 2.0f;
            disp_decoder.ResetCentroid(center);

            transform.localPosition = center;
            stereoCamera.transform.localPosition = -center;

            first_computed = true;
        }

        //init point cloud bounds
        if (pointCloudBoundsController.NeedInitBounds())
        {
            Vector3[] vertices_tmp;
            Color[] colors_tmp;
            //disp_decoder.ResetCentroid(new Vector3(0, 0, 0));
            disp_decoder.DecodeDispTex(texDisparity, texRGB, out vertices_tmp, out colors_tmp);

            Vector3 minVec, maxVec;
            GetMinMaxVtx(vertices_tmp, out minVec, out maxVec);
            Vector3 center = (minVec + maxVec) / 2.0f;
            disp_decoder.MomentumSetCentroid(center);
            stereoCamera.transform.localPosition = stereoCamera.transform.localPosition - center;

            Vector3 center_world = transform.TransformPoint(center);
            Vector3 scale = this.transform.localScale.x * (maxVec - minVec) *  1.1f;
            pointCloudBoundsController.InitPointCloudBounds(center_world, scale);
        }
        // compute pos and col
        Vector3[] vertices;
        Color[] colors;
        disp_decoder.DecodeDispTex(texDisparity, texRGB, out vertices, out colors);

        // load to mesh
        renderer.UpdateMesh(vertices, colors);
    }

}
