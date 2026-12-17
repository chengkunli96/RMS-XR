using System.Collections;
using System.Collections.Generic;
using UnityEngine;

using Microsoft.MixedReality.Toolkit.Input;
using Microsoft.MixedReality.Toolkit.Utilities;
using Microsoft.MixedReality.Toolkit.UI;
using Microsoft.MixedReality.Toolkit.UI.BoundsControl;

public class BoundsController : MonoBehaviour
{
    // Start is called before the first frame update
    private Vector3 init_pos;
    private Vector3 init_scale;
    bool need_init_bounds;
    bool is_available;
    public bool is_manipulated;
    void Start()
    {
        need_init_bounds = false;
        is_available = false;
        is_manipulated = false;
    }

    // Update is called once per frame
    void Update()
    {

    }

    public void InitBounds(Vector3 center, Vector3 scale)
    {;
        init_pos = center;
        this.transform.localPosition = center;

        init_scale = scale;
        this.transform.localScale = scale;

    }

    public float GetScale()
    {
        float current = this.transform.localScale.x;
        float init = init_scale.x;
        return current / init;
    }

    public Vector3 GetPosShift()
    {
        return this.transform.localPosition - init_pos;
    }

    public Vector3 GetPosition()
    {
        return this.transform.localPosition;
    }

    public Vector3 GetRotation()
    {
        return this.transform.localEulerAngles;
    }

    public void InitPointCloudBounds(Vector3 center, Vector3 scale)
    {
        // Debug.Log("++++++++++++++++++++++");
        InitBounds(center, scale);

        this.gameObject.GetComponent<ObjectManipulator>().enabled = true;
        this.gameObject.GetComponent<BoundsControl>().enabled = true;
        this.gameObject.GetComponent<BoxCollider>().enabled = true;

        need_init_bounds = false;
        is_available = true;
    }

    public bool NeedInitBounds()
    {
        return need_init_bounds;
    }

    public bool IsAvailable()
    {
        return is_available;
    }
    public void OpenPointCloudBounds()
    {
        need_init_bounds = true;
    }


    public void ClosePointCloudBounds()
    {
        this.gameObject.GetComponent<ObjectManipulator>().enabled = false;
        this.gameObject.GetComponent<BoundsControl>().enabled = false;
        this.gameObject.GetComponent<BoxCollider>().enabled = false;
        is_available = false;
    }

    public void SetManipulatedStatus(bool flag)
    {
        is_manipulated = flag;
    }

    public bool IsManipulated()
    {
        return is_manipulated;
    }


}
